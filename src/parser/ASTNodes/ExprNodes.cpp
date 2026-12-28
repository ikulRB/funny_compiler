#include <cstdint>
#include <string>
#include <vector>
#include "ASTNodes/ExprNodes.h"

namespace parser {

size_t endOfExpr(std::vector<lexer::Token> &tokens, size_t position) {
    size_t startPosition = position;
    int32_t depth = 0;
    while (position < tokens.size()) {
        lexer::TokenType tokenType = peek(tokens, position).type;
        if (depth == 0) {
            if (tokenType == lexer::EOF_TOKEN || tokenType == lexer::SEMICOLON ||
                tokenType == lexer::COMMA || tokenType == lexer::RPAREN ||
                tokenType == lexer::RBRACKET || tokenType == lexer::LBRACE ||
                tokenType == lexer::RBRACE || tokenType == lexer::AND ||
                tokenType == lexer::OR || tokenType == lexer::ARROW ||
                tokenType == lexer::EQ || tokenType == lexer::NEQ ||
                tokenType == lexer::LT || tokenType == lexer::LE ||
                tokenType == lexer::GT || tokenType == lexer::GE ||
                tokenType == lexer::FUNCTION || tokenType == lexer::FORMULA ||
                tokenType == lexer::USES || tokenType == lexer::ENSURES ||
                tokenType == lexer::RETURNS || tokenType == lexer::IF ||
                tokenType == lexer::WHILE || tokenType == lexer::ASSERT ||
                tokenType == lexer::ASSUME) {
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

int32_t findLowestOp(std::vector<lexer::Token> &tokens, size_t position, size_t end) {
    int32_t depth = 0;
    int32_t lastAdd = -1;
    int32_t lastMul = -1;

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

        if (tokenType == lexer::PLUS || tokenType == lexer::MINUS) {
            if (index == 0) continue;

            lexer::TokenType previousType = peek(tokens, position + index - 1).type;
            if (previousType == lexer::PLUS || previousType == lexer::MINUS ||
                previousType == lexer::STAR || previousType == lexer::SLASH ||
                previousType == lexer::LPAREN || previousType == lexer::LBRACKET ||
                previousType == lexer::COMMA || previousType == lexer::ASSIGN ||
                (previousType >= lexer::EQ && previousType <= lexer::GE)) {
                continue;
            }

            lastAdd = static_cast<int32_t>(index);
        } else if (tokenType == lexer::STAR || tokenType == lexer::SLASH) {
            lastMul = static_cast<int32_t>(index);
        }
    }
    if (lastAdd != -1) return lastAdd;
    return lastMul;
}

ExprNode *parseExpr(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context, size_t end);

ExprNode *parseAtom(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context, size_t end) {
    if (position >= end) error(tokens, position, "expected expression");

    lexer::TokenType tokenType = peek(tokens, position).type;
    switch (tokenType) {
        case lexer::NUMBER:
            return context.make<NumberNode>(tokens, position);

        case lexer::MINUS:
            return context.make<UnaryOpNode>(tokens, position, context);

        case lexer::LPAREN: {
            advance(tokens, position);
            size_t exprEnd = endOfExpr(tokens, position);
            ExprNode *expression = parseExpr(tokens, position, context, exprEnd);
            expect(tokens, position, lexer::RPAREN, ")");
            return expression;
        }
        case lexer::IDENT:
            if (position + 1 < end && peek(tokens, position + 1).type == lexer::LPAREN)
                return context.make<CallNode>(tokens, position, context);
            if (position + 1 < end && peek(tokens, position + 1).type == lexer::LBRACKET)
                return context.make<ArrayAccessNode>(tokens, position, context);
            return context.make<VarNode>(tokens, position);

        default:
            error(tokens, position, "expected expression");
    }
}

ExprNode *parseExpr(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context, size_t end) {
    int32_t relativeOpPosition = findLowestOp(tokens, position, end);
    if (relativeOpPosition == -1) return parseAtom(tokens, position, context, end);

    size_t opPosition = position + static_cast<size_t>(relativeOpPosition);
    char op = peek(tokens, opPosition).value[0];

    size_t leftPosition = position;
    ExprNode *left = parseExpr(tokens, leftPosition, context, opPosition);
    if (leftPosition != opPosition) error(tokens, leftPosition, "unexpected token in expression");

    size_t rightPosition = opPosition + 1;
    ExprNode *right = parseExpr(tokens, rightPosition, context, end);
    if (rightPosition != end) error(tokens, rightPosition, "unexpected token in expression");

    position = end;
    return context.make<BinOpNode>(tokens, position, op, left, right);
}

ExprNode *ExprNode::create(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    size_t end = endOfExpr(tokens, position);
    ExprNode *expression = parseExpr(tokens, position, context, end);
    if (position != end) error(tokens, position, "unexpected token in expression");
    return expression;
}

AssignableNode *AssignableNode::create(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    if (peek(tokens, position + 1).type == lexer::LBRACKET)
        return context.make<ArrayAccessNode>(tokens, position, context);
    return context.make<VarNode>(tokens, position);
}

VarNode::VarNode(std::vector<lexer::Token> &tokens, size_t &position) {
    init(peek(tokens, position), *this);
    ident = expect(tokens, position, lexer::IDENT).value;
}

ArrayAccessNode::ArrayAccessNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    ident = expect(tokens, position, lexer::IDENT).value;
    while (peek(tokens, position).type == lexer::LBRACKET) {
        advance(tokens, position);
        indexes.push_back(ExprNode::create(tokens, position, context));
        expect(tokens, position, lexer::RBRACKET);
    }
}

NumberNode::NumberNode(std::vector<lexer::Token> &tokens, size_t &position) {
    init(peek(tokens, position), *this);
    value = static_cast<uint32_t>(std::stoul(expect(tokens, position, lexer::NUMBER, "number").value));
}

BinOpNode::BinOpNode(std::vector<lexer::Token> &tokens, size_t &position, char op,
                     ExprNode *left, ExprNode *right)
                     : op(op), left(left), right(right) {
    init(peek(tokens, position), *this);
}

UnaryOpNode::UnaryOpNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    op = '-';
    advance(tokens, position);
    operand = parseAtom(tokens, position, context, endOfExpr(tokens, position));
}

CallNode::CallNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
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