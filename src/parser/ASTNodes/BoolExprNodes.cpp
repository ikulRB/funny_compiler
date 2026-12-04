#include "ASTNodes/BoolExprNodes.h"

namespace parser {

unsigned endOfBoolExpr(std::vector<lexer::Token> &tokens, unsigned pos) {
    int depth = 0;
    while (pos < tokens.size()) {
        lexer::TokenType token = peek(tokens, pos).type;
        if (depth == 0 && (token == lexer::EOF_TOKEN || token == lexer::SEMICOLON || token == lexer::COMMA
                           || token == lexer::RPAREN || token == lexer::RBRACKET
                           || token == lexer::LBRACE || token == lexer::RBRACE
                           || token == lexer::FUNCTION || token == lexer::FORMULA
                           || token == lexer::USES || token == lexer::ENSURES || token == lexer::RETURNS)) {
            return pos;
        }
        if      (token == lexer::LPAREN || token == lexer::LBRACKET || token == lexer::LBRACE) depth++;
        else if (token == lexer::RPAREN || token == lexer::RBRACKET || token == lexer::RBRACE) depth--;
        
        pos++;
    }
    return pos;
}

int findLowestBoolOp(std::vector<lexer::Token> &tokens, unsigned pos, unsigned end) {
    int depth = 0;
    int firstImp = -1;
    int lastOr = -1;
    int lastAnd = -1;

    for (unsigned i = 0; end >= pos && i < end - pos; i++) {
        lexer::TokenType token = peek(tokens, pos + i).type;

        if (token == lexer::LPAREN || token == lexer::LBRACKET || token == lexer::LBRACE)
            { depth++; continue; }
        if (token == lexer::RPAREN || token == lexer::RBRACKET || token == lexer::RBRACE)
            { depth--; continue; }
        if (depth != 0) continue;

        if (token == lexer::ARROW) { if (firstImp == -1) firstImp = i; }
        else if (token == lexer::OR)  lastOr  = i;
        else if (token == lexer::AND) lastAnd = i;
    }

    if (firstImp != -1) return firstImp;
    if (lastOr   != -1) return lastOr;
    return lastAnd;
}

bool isArithmeticOrCompareStart(std::vector<lexer::Token> &tokens, unsigned pos, unsigned end) {
    unsigned i = pos;
    if (i < end && peek(tokens, i).type == lexer::IDENT) i++; // пропускаем имя функции, если есть
    if (i >= end || peek(tokens, i).type != lexer::LPAREN) return false;

    int depth = 0;
    while (i < end) {
        lexer::TokenType t = peek(tokens, i).type;
        if (t == lexer::LPAREN) depth++;
        else if (t == lexer::RPAREN) {
            depth--;
            if (depth == 0) {
                i++; // переходим на токен сразу после парной ')'
                break;
            }
        }
        i++;
    }
    if (i >= end) return false;

    lexer::TokenType afterParen = peek(tokens, i).type;
    return afterParen == lexer::PLUS || afterParen == lexer::MINUS ||
           afterParen == lexer::STAR || afterParen == lexer::SLASH ||
           (afterParen >= lexer::EQ && afterParen <= lexer::GE);
}

BoolExprNode *parseBoolExpr(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx, unsigned end, bool allowQuantifiers);

BoolExprNode *parseBoolAtom(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx, unsigned end, bool allowQuantifiers) {
    if (pos >= end) error(tokens, pos, "expected expression");

    lexer::TokenType token = peek(tokens, pos).type;
    switch (token) {
        case lexer::TRUE:
            advance(tokens, pos);
            return ctx.make<BoolNode>(tokens, pos, true);
        case lexer::FALSE:
            advance(tokens, pos);
            return ctx.make<BoolNode>(tokens, pos, false);

        case lexer::NOT: {
            advance(tokens, pos);
            BoolExprNode *operand = parseBoolAtom(tokens, pos, ctx, end, allowQuantifiers);
            return ctx.make<LogicNode>(tokens, pos, LogicNode::NOT, operand);
        }

        case lexer::LPAREN: {
            if (isArithmeticOrCompareStart(tokens, pos, end))
                return ctx.make<ComparisonNode>(tokens, pos, ctx);

            advance(tokens, pos);
            unsigned innerEnd = endOfBoolExpr(tokens, pos);
            BoolExprNode *expr = parseBoolExpr(tokens, pos, ctx, innerEnd, allowQuantifiers);
            expect(tokens, pos, lexer::RPAREN, ")");
            return expr;
        }

        case lexer::FORALL:
        case lexer::EXISTS:
            if (allowQuantifiers) return ctx.make<QuantifierNode>(tokens, pos, ctx);
            error(tokens, pos, "quantifier not allowed here");

        case lexer::IDENT:
            if (!isArithmeticOrCompareStart(tokens, pos, end) &&
                pos + 1 < end && peek(tokens, pos + 1).type == lexer::LPAREN) {
                return ctx.make<FormulaRefNode>(tokens, pos, ctx);
            }
            return ctx.make<ComparisonNode>(tokens, pos, ctx);

        case lexer::NUMBER:
        case lexer::MINUS:
            return ctx.make<ComparisonNode>(tokens, pos, ctx);

        default:
            error(tokens, pos, "expected boolean expression");
    }
}

BoolExprNode *parseBoolExpr(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx, unsigned end, bool allowQuantifiers) {
    int relativeOpPos = findLowestBoolOp(tokens, pos, end);
    if (relativeOpPos == -1) return parseBoolAtom(tokens, pos, ctx, end, allowQuantifiers);

    unsigned opPos = pos + relativeOpPos;
    lexer::TokenType opType = peek(tokens, opPos).type;

    unsigned leftPos = pos;
    BoolExprNode *left = parseBoolExpr(tokens, leftPos, ctx, opPos, allowQuantifiers);
    if (leftPos != opPos) error(tokens, leftPos, "unexpected token in boolean expression");

    unsigned rightPos = opPos + 1;
    BoolExprNode *right = parseBoolExpr(tokens, rightPos, ctx, end, allowQuantifiers);
    if (rightPos != end) error(tokens, rightPos, "unexpected token in boolean expression");

    pos = end;
    
    switch (opType) {
        case lexer::ARROW: return ctx.make<LogicNode>(tokens, pos, LogicNode::IMPLICATION, left, right);
        case lexer::AND:   return ctx.make<LogicNode>(tokens, pos, LogicNode::AND, left, right);
        case lexer::OR:    return ctx.make<LogicNode>(tokens, pos, LogicNode::OR, left, right);
        default:           error(tokens, pos, "unexpected operator");
    }
}

BoolExprNode *BoolExprNode::create(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx, bool allowQuantifiers) {
    unsigned end = endOfBoolExpr(tokens, pos);
    BoolExprNode *expr = parseBoolExpr(tokens, pos, ctx, end, allowQuantifiers);
    if (pos != end) error(tokens, pos, "unexpected token in boolean expression");
    return expr;
}

BoolNode::BoolNode(std::vector<lexer::Token> &tokens, unsigned &pos, bool value) : value(value) {
    init(peek(tokens, pos), *this);
}

LogicNode::LogicNode(std::vector<lexer::Token> &tokens, unsigned &pos, LogicOperator op, BoolExprNode *operand) : op(op) {
    init(peek(tokens, pos), *this);
    operands.push_back(operand);
}

LogicNode::LogicNode(std::vector<lexer::Token> &tokens, unsigned &pos, LogicOperator op, BoolExprNode *left, BoolExprNode *right) : op(op) {
    init(peek(tokens, pos), *this);
    operands.push_back(left);
    operands.push_back(right);
}

ComparisonNode::ComparisonNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    left = ExprNode::create(tokens, pos, ctx);

    lexer::Token token = peek(tokens, pos);
    switch (token.type) {
        case lexer::TokenType::EQ:  op = CompareOperator::EQ;  break;
        case lexer::TokenType::NEQ: op = CompareOperator::NEQ; break;
        case lexer::TokenType::LT:  op = CompareOperator::LT;  break;
        case lexer::TokenType::LE:  op = CompareOperator::LE;  break;
        case lexer::TokenType::GT:  op = CompareOperator::GT;  break;
        case lexer::TokenType::GE:  op = CompareOperator::GE;  break;

        default:
            error(tokens, pos, "expected comparasion operator");
    }
    advance(tokens, pos);
    right = ExprNode::create(tokens, pos, ctx);
}

QuantifierNode::QuantifierNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    lexer::Token token = peek(tokens, pos);
    switch (token.type) {
        case lexer::TokenType::FORALL: quantifier = Quantifier::FORALL; break;
        case lexer::TokenType::EXISTS: quantifier = Quantifier::EXISTS; break;

        default:
            error(tokens, pos, "expected quantifier");
    }
    advance(tokens, pos);

    expect(tokens, pos, lexer::LPAREN, "(");
    var = ctx.make<ParamNode>(tokens, pos, ctx);
    expect(tokens, pos, lexer::PIPE, "|");
    predicate = BoolExprNode::create(tokens, pos, ctx, true);
    expect(tokens, pos, lexer::RPAREN, ")");
}

FormulaRefNode::FormulaRefNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    ident = expect(tokens, pos, lexer::IDENT).value;
    expect(tokens, pos, lexer::LPAREN, "(");

    if (peek(tokens, pos).type != lexer::RPAREN) {
        args.push_back(ExprNode::create(tokens, pos, ctx));
        while (peek(tokens, pos).type == lexer::COMMA) {
            advance(tokens, pos);
            args.push_back(ExprNode::create(tokens, pos, ctx));
        }
    }
    expect(tokens, pos, lexer::RPAREN, ")");
}

} // namespace parser