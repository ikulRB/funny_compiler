#include <cstdint>
#include <vector>
#include "ASTNodes/StatementNodes.h"

namespace parser {

StatementNode *StatementNode::create(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    lexer::TokenType tokenType = peek(tokens, position).type;
    switch (tokenType) {
        case lexer::IF:
            return context.make<IfNode>(tokens, position, context);
        case lexer::WHILE:
            return context.make<WhileNode>(tokens, position, context);
        case lexer::LBRACE:
            return context.make<BlockNode>(tokens, position, context);
        case lexer::ASSERT:
            return context.make<AssertNode>(tokens, position, context);
        case lexer::ASSUME:
            return context.make<AssumeNode>(tokens, position, context);
        case lexer::IDENT:
            return context.make<AssignNode>(tokens, position, context);
        default:
            error(tokens, position, "expected statement");
    }
}

BlockNode::BlockNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    expect(tokens, position, lexer::LBRACE, "{");
    while (peek(tokens, position).type != lexer::RBRACE) {
        nodes.push_back(StatementNode::create(tokens, position, context));
    }
    expect(tokens, position, lexer::RBRACE, "}");
}

AssignNode::AssignNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    target.push_back(AssignableNode::create(tokens, position, context));
    while (peek(tokens, position).type == lexer::COMMA) {
        advance(tokens, position);
        target.push_back(AssignableNode::create(tokens, position, context));
    }

    expect(tokens, position, lexer::ASSIGN, "=");
    if (target.size() > 1)
        value = context.make<CallNode>(tokens, position, context);
    else
        value = ExprNode::create(tokens, position, context);

    expect(tokens, position, lexer::SEMICOLON, ";");
}

IfNode::IfNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    expect(tokens, position, lexer::IF, "if");

    expect(tokens, position, lexer::LPAREN, "(");
    condition = BoolExprNode::create(tokens, position, context, false);
    expect(tokens, position, lexer::RPAREN, ")");
    thenNode = StatementNode::create(tokens, position, context);

    if (peek(tokens, position).type == lexer::ELSE) {
        advance(tokens, position);
        elseNode = StatementNode::create(tokens, position, context);
    }
}

WhileNode::WhileNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    expect(tokens, position, lexer::WHILE, "while");

    expect(tokens, position, lexer::LPAREN, "(");
    condition = BoolExprNode::create(tokens, position, context, false);
    expect(tokens, position, lexer::RPAREN, ")");

    if (peek(tokens, position).type == lexer::INVARIANT) {
        advance(tokens, position);
        invariant = BoolExprNode::create(tokens, position, context, true);
    }

    body = StatementNode::create(tokens, position, context);
}

AssertNode::AssertNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    expect(tokens, position, lexer::ASSERT, "assert");
    predicate = BoolExprNode::create(tokens, position, context, true);
    expect(tokens, position, lexer::SEMICOLON, ";");
}

AssumeNode::AssumeNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    expect(tokens, position, lexer::ASSUME, "assume");
    predicate = BoolExprNode::create(tokens, position, context, true);
    expect(tokens, position, lexer::SEMICOLON, ";");
}

} // namespace parser