#include "ASTNodes/ExprNodes.h"

namespace parser {

unsigned endOfExpr(std::vector<lexer::Token> &tokens, unsigned pos) {
    int depth = 0;
    while (pos < tokens.size()) {
        lexer::TokenType token = peek(tokens, pos).type;
        if (depth == 0 && (token == lexer::EOF_TOKEN || token == lexer::SEMICOLON || token == lexer::COMMA
                           || token == lexer::RPAREN || token == lexer::RBRACKET
                           || token == lexer::LBRACE || token == lexer::RBRACE
                           || token == lexer::AND || token == lexer::OR || token == lexer::ARROW
                           || token == lexer::EQ || token == lexer::NEQ
                           || token == lexer::LT || token == lexer::LE
                           || token == lexer::GT || token == lexer::GE
                           || token == lexer::FUNCTION || token == lexer::FORMULA
                           || token == lexer::USES || token == lexer::ENSURES || token == lexer::RETURNS)) {
            return pos;
        }
        if (token == lexer::LPAREN || token == lexer::LBRACKET || token == lexer::LBRACE)      depth++;
        else if (token == lexer::RPAREN || token == lexer::RBRACKET || token == lexer::RBRACE) depth--;
        
        pos++;
    }
    return pos;
}

int findLowestOp(std::vector<lexer::Token> &tokens, unsigned pos, unsigned end) {
    int depth = 0;
    int lastAdd = -1;
    int lastMul = -1;

    for (unsigned i = 0; end >= pos && i < end - pos; i++) {
        lexer::TokenType token = peek(tokens, pos + i).type;

        if (token == lexer::LPAREN || token == lexer::LBRACKET || token == lexer::LBRACE)
            { depth++; continue; }
        if (token == lexer::RPAREN || token == lexer::RBRACKET || token == lexer::RBRACE)
            { depth--; continue; }
        if (depth != 0) continue;

        if (token == lexer::PLUS || token == lexer::MINUS) {
            if (i == 0) continue;
            
            lexer::TokenType prev = peek(tokens, pos + i - 1).type;
            if (prev == lexer::PLUS || prev == lexer::MINUS || prev == lexer::STAR || prev == lexer::SLASH
                || prev == lexer::LPAREN || prev == lexer::LBRACKET || prev == lexer::COMMA
                || prev == lexer::ASSIGN || (prev >= lexer::EQ && prev <= lexer::GE)) {
                continue;
            }
            
            lastAdd = i;
        }
        else if (token == lexer::STAR || token == lexer::SLASH)
            lastMul = i;
    }
    if (lastAdd != -1) return lastAdd;
    return lastMul;
}

ExprNode *parseExpr(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx, unsigned end);

ExprNode *parseAtom(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx, unsigned end) {
    if (pos >= end) error(tokens, pos, "expected expression");

    lexer::TokenType token = peek(tokens, pos).type;
    switch (token) {
        case lexer::NUMBER:
            return ctx.make<NumberNode>(tokens, pos);

        case lexer::MINUS:
            return ctx.make<UnaryOpNode>(tokens, pos, ctx);

        case lexer::LPAREN: {
            advance(tokens, pos);
            unsigned exprEnd = endOfExpr(tokens, pos);
            ExprNode *expr = parseExpr(tokens, pos, ctx, exprEnd);
            expect(tokens, pos, lexer::RPAREN, ")");
            return expr;
        }
        case lexer::IDENT:
            if (pos + 1 < end && peek(tokens, pos + 1).type == lexer::LPAREN)
                return ctx.make<CallNode>(tokens, pos, ctx);
            if (pos + 1 < end && peek(tokens, pos + 1).type == lexer::LBRACKET)
                return ctx.make<ArrayAccessNode>(tokens, pos, ctx);
            return ctx.make<VarNode>(tokens, pos);

        default:
            error(tokens, pos, "expected expression");
    }
}

ExprNode *parseExpr(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx, unsigned end) {
    int relativeOpPos = findLowestOp(tokens, pos, end);
    if (relativeOpPos == -1) return parseAtom(tokens, pos, ctx, end);

    unsigned opPos = pos + relativeOpPos;
    char op = peek(tokens, opPos).value[0];

    unsigned leftPos = pos;
    ExprNode *left = parseExpr(tokens, leftPos, ctx, opPos);
    if (leftPos != opPos) error(tokens, leftPos, "unexpected token in expression");

    unsigned rightPos = opPos + 1;
    ExprNode *right = parseExpr(tokens, rightPos, ctx, end);
    if (rightPos != end) error(tokens, rightPos, "unexpected token in expression");

    pos = end;
    return ctx.make<BinOpNode>(tokens, pos, op, left, right);
}

ExprNode *ExprNode::create(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    unsigned end = endOfExpr(tokens, pos);
    ExprNode *expr = parseExpr(tokens, pos, ctx, end);
    if (pos != end) error(tokens, pos, "unexpected token in expression");
    return expr;
}


AssignableNode *AssignableNode::create(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    if (peek(tokens, pos + 1).type == lexer::LBRACKET)
        return ctx.make<ArrayAccessNode>(tokens, pos, ctx);
    return ctx.make<VarNode>(tokens, pos);
}

VarNode::VarNode(std::vector<lexer::Token> &tokens, unsigned &pos) {
    init(peek(tokens, pos), *this);
    ident = expect(tokens, pos, lexer::IDENT).value;
}

ArrayAccessNode::ArrayAccessNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    ident = expect(tokens, pos, lexer::IDENT).value;
    while (peek(tokens, pos).type == lexer::LBRACKET) {
        advance(tokens, pos);
        indexes.push_back(ExprNode::create(tokens, pos, ctx));
        expect(tokens, pos, lexer::RBRACKET);
    }
}

NumberNode::NumberNode(std::vector<lexer::Token> &tokens, unsigned &pos) {
    init(peek(tokens, pos), *this);
    value = std::stoul(expect(tokens, pos, lexer::NUMBER, "number").value);
}
BinOpNode::BinOpNode(std::vector<lexer::Token> &tokens, unsigned &pos, char op, ExprNode *left, ExprNode *right)
                     : op(op), left(left), right(right) {
    init(peek(tokens, pos), *this);
}

UnaryOpNode::UnaryOpNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    op = '-';
    advance(tokens, pos);
    operand = parseAtom(tokens, pos, ctx, endOfExpr(tokens, pos));
}

CallNode::CallNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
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