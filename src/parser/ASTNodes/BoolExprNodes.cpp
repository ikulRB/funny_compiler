#include <cstdint>
#include <string>
#include <vector>
#include "ASTNodes/BoolExprNodes.h"

namespace parser {

size_t endOfBoolExpr(std::vector<lexer::Token> &tokens, size_t position) {
    size_t startPosition = position;
    int32_t depth = 0;
    while (position < tokens.size()) {
        lexer::TokenType tokenType = peek(tokens, position).type;
        if (depth == 0) {
            if (tokenType == lexer::EOF_TOKEN || tokenType == lexer::SEMICOLON ||
                tokenType == lexer::COMMA || tokenType == lexer::RPAREN ||
                tokenType == lexer::RBRACKET || tokenType == lexer::LBRACE ||
                tokenType == lexer::RBRACE || tokenType == lexer::FUNCTION ||
                tokenType == lexer::FORMULA || tokenType == lexer::USES ||
                tokenType == lexer::ENSURES || tokenType == lexer::RETURNS ||
                tokenType == lexer::IF || tokenType == lexer::WHILE ||
                tokenType == lexer::ASSERT || tokenType == lexer::ASSUME) {
                return position;
            }
            if (tokenType == lexer::IDENT && position > startPosition) {
                lexer::TokenType previousType = peek(tokens, position - 1).type;
                if (previousType == lexer::IDENT || previousType == lexer::NUMBER ||
                    previousType == lexer::TRUE || previousType == lexer::FALSE ||
                    previousType == lexer::RPAREN || previousType == lexer::RBRACKET) {
                    return position;
                }
            }
        }
        if (tokenType == lexer::LPAREN || tokenType == lexer::LBRACKET || tokenType == lexer::LBRACE) depth++;
        else if (tokenType == lexer::RPAREN || tokenType == lexer::RBRACKET || tokenType == lexer::RBRACE) depth--;

        position++;
    }
    return position;
}

int32_t findLowestBoolOp(std::vector<lexer::Token> &tokens, size_t position, size_t end) {
    int32_t depth = 0;
    int32_t firstImplication = -1;
    int32_t lastOr = -1;
    int32_t lastAnd = -1;

    for (size_t index = 0; end >= position && index < end - position; index++) {
        lexer::TokenType tokenType = peek(tokens, position + index).type;

        if (tokenType == lexer::LPAREN || tokenType == lexer::LBRACKET || tokenType == lexer::LBRACE) {
            depth++;
            continue;
        }
        if (tokenType == lexer::RPAREN || tokenType == lexer::RBRACKET || tokenType == lexer::RBRACE) {
            depth--;
            continue;
        }
        if (depth != 0) continue;

        if (tokenType == lexer::ARROW) {
            if (firstImplication == -1) firstImplication = static_cast<int32_t>(index);
        } else if (tokenType == lexer::OR) {
            lastOr = static_cast<int32_t>(index);
        } else if (tokenType == lexer::AND) {
            lastAnd = static_cast<int32_t>(index);
        }
    }

    if (firstImplication != -1) return firstImplication;
    if (lastOr != -1) return lastOr;
    return lastAnd;
}

bool isArithmeticOrCompareStart(std::vector<lexer::Token> &tokens, size_t position, size_t end) {
    size_t index = position;
    if (index < end && peek(tokens, index).type == lexer::IDENT) index++;
    if (index >= end || peek(tokens, index).type != lexer::LPAREN) return false;

    int32_t depth = 0;
    while (index < end) {
        lexer::TokenType tokenType = peek(tokens, index).type;
        if (tokenType == lexer::LPAREN) depth++;
        else if (tokenType == lexer::RPAREN) {
            depth--;
            if (depth == 0) {
                index++;
                break;
            }
        }
        index++;
    }
    if (index >= end) return false;

    lexer::TokenType afterParenType = peek(tokens, index).type;
    return afterParenType == lexer::PLUS || afterParenType == lexer::MINUS ||
           afterParenType == lexer::STAR || afterParenType == lexer::SLASH ||
           (afterParenType >= lexer::EQ && afterParenType <= lexer::GE);
}

BoolExprNode *parseBoolExpr(std::vector<lexer::Token> &tokens, size_t &position,
                            ASTContext &context, size_t end, bool allowQuantifiers);

BoolExprNode *parseBoolAtom(std::vector<lexer::Token> &tokens, size_t &position,
                            ASTContext &context, size_t end, bool allowQuantifiers) {
    if (position >= end) error(tokens, position, "expected expression");

    lexer::TokenType tokenType = peek(tokens, position).type;
    switch (tokenType) {
        case lexer::TRUE:
            advance(tokens, position);
            return context.make<BoolNode>(tokens, position, true);
        case lexer::FALSE:
            advance(tokens, position);
            return context.make<BoolNode>(tokens, position, false);

        case lexer::NOT: {
            advance(tokens, position);
            BoolExprNode *operand = parseBoolAtom(tokens, position, context, end, allowQuantifiers);
            return context.make<LogicNode>(tokens, position, LogicNode::NOT, operand);
        }

        case lexer::LPAREN: {
            if (isArithmeticOrCompareStart(tokens, position, end))
                return context.make<ComparisonNode>(tokens, position, context);

            advance(tokens, position);
            size_t innerEnd = endOfBoolExpr(tokens, position);
            BoolExprNode *expression = parseBoolExpr(tokens, position, context, innerEnd, allowQuantifiers);
            expect(tokens, position, lexer::RPAREN, ")");
            return expression;
        }

        case lexer::FORALL:
        case lexer::EXISTS:
            if (allowQuantifiers) return context.make<QuantifierNode>(tokens, position, context);
            error(tokens, position, "quantifier not allowed here");

        case lexer::IDENT:
            if (!isArithmeticOrCompareStart(tokens, position, end) &&
                position + 1 < end && peek(tokens, position + 1).type == lexer::LPAREN) {
                return context.make<FormulaRefNode>(tokens, position, context);
            }
            return context.make<ComparisonNode>(tokens, position, context);

        case lexer::NUMBER:
        case lexer::MINUS:
            return context.make<ComparisonNode>(tokens, position, context);

        default:
            error(tokens, position, "expected boolean expression");
    }
}

BoolExprNode *parseBoolExpr(std::vector<lexer::Token> &tokens, size_t &position,
                            ASTContext &context, size_t end, bool allowQuantifiers) {
    int32_t relativeOpPosition = findLowestBoolOp(tokens, position, end);
    if (relativeOpPosition == -1) return parseBoolAtom(tokens, position, context, end, allowQuantifiers);

    size_t opPosition = position + static_cast<size_t>(relativeOpPosition);
    lexer::TokenType opType = peek(tokens, opPosition).type;

    size_t leftPosition = position;
    BoolExprNode *left = parseBoolExpr(tokens, leftPosition, context, opPosition, allowQuantifiers);
    if (leftPosition != opPosition) error(tokens, leftPosition, "unexpected token in boolean expression");

    size_t rightPosition = opPosition + 1;
    BoolExprNode *right = parseBoolExpr(tokens, rightPosition, context, end, allowQuantifiers);
    if (rightPosition != end) error(tokens, rightPosition, "unexpected token in boolean expression");

    position = end;

    switch (opType) {
        case lexer::ARROW: return context.make<LogicNode>(tokens, position, LogicNode::IMPLICATION, left, right);
        case lexer::AND:   return context.make<LogicNode>(tokens, position, LogicNode::AND, left, right);
        case lexer::OR:    return context.make<LogicNode>(tokens, position, LogicNode::OR, left, right);
        default:           error(tokens, position, "unexpected operator");
    }
}

BoolExprNode *BoolExprNode::create(std::vector<lexer::Token> &tokens, size_t &position,
                                   ASTContext &context, bool allowQuantifiers) {
    size_t end = endOfBoolExpr(tokens, position);
    BoolExprNode *expression = parseBoolExpr(tokens, position, context, end, allowQuantifiers);
    if (position != end) error(tokens, position, "unexpected token in boolean expression");
    return expression;
}

BoolNode::BoolNode(std::vector<lexer::Token> &tokens, size_t &position, bool value) : value(value) {
    init(peek(tokens, position), *this);
}

LogicNode::LogicNode(std::vector<lexer::Token> &tokens, size_t &position,
                     LogicOperator op, BoolExprNode *operand) : op(op) {
    init(peek(tokens, position), *this);
    operands.push_back(operand);
}

LogicNode::LogicNode(std::vector<lexer::Token> &tokens, size_t &position,
                     LogicOperator op, BoolExprNode *left, BoolExprNode *right) : op(op) {
    init(peek(tokens, position), *this);
    operands.push_back(left);
    operands.push_back(right);
}

ComparisonNode::ComparisonNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    left = ExprNode::create(tokens, position, context);

    lexer::Token token = peek(tokens, position);
    switch (token.type) {
        case lexer::TokenType::EQ:  op = CompareOperator::EQ;  break;
        case lexer::TokenType::NEQ: op = CompareOperator::NEQ; break;
        case lexer::TokenType::LT:  op = CompareOperator::LT;  break;
        case lexer::TokenType::LE:  op = CompareOperator::LE;  break;
        case lexer::TokenType::GT:  op = CompareOperator::GT;  break;
        case lexer::TokenType::GE:  op = CompareOperator::GE;  break;

        default:
            error(tokens, position, "expected comparasion operator");
    }
    advance(tokens, position);
    right = ExprNode::create(tokens, position, context);
}

QuantifierNode::QuantifierNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    lexer::Token token = peek(tokens, position);
    switch (token.type) {
        case lexer::TokenType::FORALL: quantifier = Quantifier::FORALL; break;
        case lexer::TokenType::EXISTS: quantifier = Quantifier::EXISTS; break;

        default:
            error(tokens, position, "expected quantifier");
    }
    advance(tokens, position);

    expect(tokens, position, lexer::LPAREN, "(");
    variable = context.make<ParamNode>(tokens, position, context);
    expect(tokens, position, lexer::PIPE, "|");
    predicate = BoolExprNode::create(tokens, position, context, true);
    expect(tokens, position, lexer::RPAREN, ")");
}

FormulaRefNode::FormulaRefNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    ident = expect(tokens, position, lexer::IDENT).value;
    expect(tokens, position, lexer::LPAREN, "(");

    if (peek(tokens, position).type != lexer::RPAREN) {
        args.push_back(ExprNode::create(tokens, position, context));
        while (peek(tokens, position).type == lexer::COMMA) {
            advance(tokens, position);
            args.push_back(ExprNode::create(tokens, position, context));
        }
    }
    expect(tokens, position, lexer::RPAREN, ")");
}

} // namespace parser