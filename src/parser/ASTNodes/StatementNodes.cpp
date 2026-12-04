#include "ASTNodes/StatementNodes.h"

namespace parser {

StatementNode *StatementNode::create(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    lexer::TokenType token = peek(tokens, pos).type;
    switch (token) {
        case lexer::IF:
            return ctx.make<IfNode>(tokens, pos, ctx);
        case lexer::WHILE:
            return ctx.make<WhileNode>(tokens, pos, ctx);
        case lexer::LBRACE:
            return ctx.make<BlockNode>(tokens, pos, ctx);
        case lexer::ASSERT:
            return ctx.make<AssertNode>(tokens, pos, ctx);
        case lexer::ASSUME:
            return ctx.make<AssumeNode>(tokens, pos, ctx);
        case lexer::IDENT:
            return ctx.make<AssignNode>(tokens, pos, ctx);
        default:
            error(tokens, pos, "expected statement");
    }
}

BlockNode::BlockNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    expect(tokens, pos, lexer::LBRACE, "{");
    while (peek(tokens, pos).type != lexer::RBRACE) {
        nodes.push_back(StatementNode::create(tokens, pos, ctx));
    }
    expect(tokens, pos, lexer::RBRACE, "}");
}

AssignNode::AssignNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    target.push_back(AssignableNode::create(tokens, pos, ctx));
    while (peek(tokens, pos).type == lexer::COMMA) {
        advance(tokens, pos);
        target.push_back(AssignableNode::create(tokens, pos, ctx));
    }

    expect(tokens, pos, lexer::ASSIGN, "=");
    if (target.size() > 1)
        value = ctx.make<CallNode>(tokens, pos, ctx);
    else
        value = ExprNode::create(tokens, pos, ctx);

    expect(tokens, pos, lexer::SEMICOLON, ";");
}

IfNode::IfNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    expect(tokens, pos, lexer::IF, "if");

    expect(tokens, pos, lexer::LPAREN, "(");
    condition = BoolExprNode::create(tokens, pos, ctx, false);
    expect(tokens, pos, lexer::RPAREN, ")");
    thenNode = StatementNode::create(tokens, pos, ctx);

    if (peek(tokens, pos).type == lexer::ELSE) {
        advance(tokens, pos);
        elseNode = StatementNode::create(tokens, pos, ctx);
    }
}

WhileNode::WhileNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    expect(tokens, pos, lexer::WHILE, "while");

    expect(tokens, pos, lexer::LPAREN, "(");
    condition = BoolExprNode::create(tokens, pos, ctx, false);
    expect(tokens, pos, lexer::RPAREN, ")");

    if (peek(tokens, pos).type == lexer::INVARIANT) {
        advance(tokens, pos);
        invariant = BoolExprNode::create(tokens, pos, ctx, true);
    }

    body = StatementNode::create(tokens, pos, ctx);
}

AssertNode::AssertNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    expect(tokens, pos, lexer::ASSERT, "assert");
    predicate = BoolExprNode::create(tokens, pos, ctx, true);
    expect(tokens, pos, lexer::SEMICOLON, ";");
}

AssumeNode::AssumeNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    expect(tokens, pos, lexer::ASSUME, "assume");
    predicate = BoolExprNode::create(tokens, pos, ctx, true);
    expect(tokens, pos, lexer::SEMICOLON, ";");
}

} // namespace parser