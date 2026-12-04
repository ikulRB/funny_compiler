#include "ASTNodes/TopLevelNodes.h"

namespace parser {

LocalVar::LocalVar(std::string ident, TypeNode::Type type, bool isParam, bool isReturn)
                   : ident(ident), type(type), isParam(isParam), isReturn(isReturn) {}

FunctionNode::FunctionNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    expect(tokens, pos, lexer::FUNCTION, "function");
    ident = expect(tokens, pos, lexer::IDENT).value;

    expect(tokens, pos, lexer::LPAREN, "(");
    while (peek(tokens, pos).type != lexer::RPAREN) {
        params.push_back(ctx.make<ParamNode>(tokens, pos, ctx));
        if (peek(tokens, pos).type == lexer::COMMA)
            advance(tokens, pos);
        else
            break;
    }
    expect(tokens, pos, lexer::RPAREN, ")");

    lexer::Token token = peek(tokens, pos);
    if (token.type == lexer::REQUIRES) {
        advance(tokens, pos);
        requires_ = BoolExprNode::create(tokens, pos, ctx, true);
    }

    expect(tokens, pos, lexer::RETURNS, "returns");
    returns.push_back(ctx.make<ParamNode>(tokens, pos, ctx));
    while (peek(tokens, pos).type == lexer::COMMA) {
        advance(tokens, pos);
        returns.push_back(ctx.make<ParamNode>(tokens, pos, ctx));
    }
    
    token = peek(tokens, pos);
    if (token.type == lexer::ENSURES) {
        advance(tokens, pos);
        ensures = BoolExprNode::create(tokens, pos, ctx, true);
    }

    token = peek(tokens, pos);
    if (token.type == lexer::USES) {
        advance(tokens, pos);
        uses.push_back(ctx.make<LocalVarNode>(tokens, pos, ctx));
        while (peek(tokens, pos).type == lexer::COMMA) {
            advance(tokens, pos);
            uses.push_back(ctx.make<LocalVarNode>(tokens, pos, ctx));
        }
    }

    body = StatementNode::create(tokens, pos, ctx);
}

FormulaNode::FormulaNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    expect(tokens, pos, lexer::FORMULA, "formula");
    ident = expect(tokens, pos, lexer::IDENT).value;

    expect(tokens, pos, lexer::LPAREN, "(");
    while (peek(tokens, pos).type != lexer::RPAREN) {
        params.push_back(ctx.make<ParamNode>(tokens, pos, ctx));
        if (peek(tokens, pos).type == lexer::COMMA)
            advance(tokens, pos);
        else
            break;
    }
    expect(tokens, pos, lexer::RPAREN, ")");

    expect(tokens, pos, lexer::FAT_ARROW, "=>");
    predicate = BoolExprNode::create(tokens, pos, ctx, true);
}

ModuleNode::ModuleNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    while (peek(tokens, pos).type != lexer::EOF_TOKEN) {
        TopLevelNode *node = nullptr;
        switch (peek(tokens, pos).type) {
            case lexer::FUNCTION: node = ctx.make<FunctionNode>(tokens, pos, ctx); break;
            case lexer::FORMULA:  node = ctx.make<FormulaNode>(tokens, pos, ctx);  break;
            default:       error(tokens, pos, "expected function or formula");
        }
        nodes.push_back(node);
    }
}

} // namespace parser