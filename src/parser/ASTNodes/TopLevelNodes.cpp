#include <cstdint>
#include <string>
#include <vector>
#include "ASTNodes/TopLevelNodes.h"
#include "diagnostics.h"

namespace parser {

LocalVar::LocalVar(std::string ident, TypeNode::Type type, uint32_t dims, bool isParam, bool isReturn)
    : ident(std::move(ident)), type(type), dims(dims), isParam(isParam), isReturn(isReturn) {}

FunctionNode::FunctionNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    expect(tokens, position, lexer::FUNCTION, "function");
    ident = expect(tokens, position, lexer::IDENT).value;

    expect(tokens, position, lexer::LPAREN, "(");
    bool expectIdent = false;
    while (peek(tokens, position).type != lexer::RPAREN || expectIdent) {
        params.push_back(context.make<ParamNode>(tokens, position, context));
        expectIdent = false;
        if (peek(tokens, position).type == lexer::COMMA) {
            advance(tokens, position);
            expectIdent = true;
        } else break;
    }
    expect(tokens, position, lexer::RPAREN, ")");

    lexer::Token token = peek(tokens, position);
    if (token.type == lexer::REQUIRES) {
        advance(tokens, position);
        requires_ = BoolExprNode::create(tokens, position, context, true);
    }

    expect(tokens, position, lexer::RETURNS, "returns");
    returns.push_back(context.make<ParamNode>(tokens, position, context));
    while (peek(tokens, position).type == lexer::COMMA) {
        advance(tokens, position);
        returns.push_back(context.make<ParamNode>(tokens, position, context));
    }

    token = peek(tokens, position);
    if (token.type == lexer::ENSURES) {
        advance(tokens, position);
        ensures = BoolExprNode::create(tokens, position, context, true);
    }

    token = peek(tokens, position);
    if (token.type == lexer::USES) {
        advance(tokens, position);
        uses.push_back(context.make<LocalVarNode>(tokens, position, context));
        while (peek(tokens, position).type == lexer::COMMA) {
            advance(tokens, position);
            uses.push_back(context.make<LocalVarNode>(tokens, position, context));
        }
    }

    body = StatementNode::create(tokens, position, context);
}

FormulaNode::FormulaNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    expect(tokens, position, lexer::FORMULA, "formula");
    ident = expect(tokens, position, lexer::IDENT).value;

    expect(tokens, position, lexer::LPAREN, "(");
    bool expectIdent = false;
    while (peek(tokens, position).type != lexer::RPAREN || expectIdent) {
        params.push_back(context.make<ParamNode>(tokens, position, context));
        expectIdent = false;
        if (peek(tokens, position).type == lexer::COMMA) {
            advance(tokens, position);
            expectIdent = true;
        } else break;
    }
    expect(tokens, position, lexer::RPAREN, ")");

    expect(tokens, position, lexer::FAT_ARROW, "=>");
    predicate = BoolExprNode::create(tokens, position, context, true);
}

ModuleNode::ModuleNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    while (peek(tokens, position).type != lexer::EOF_TOKEN) {
        TopLevelNode *node = nullptr;
        try {
            switch (peek(tokens, position).type) {
                case lexer::FUNCTION: node = context.make<FunctionNode>(tokens, position, context); break;
                case lexer::FORMULA:  node = context.make<FormulaNode>(tokens, position, context);  break;
                default: error(tokens, position, "expected function or formula");
            }
            nodes.push_back(node);
        } catch (diag::AbortParse &) {
            while (peek(tokens, position).type != lexer::EOF_TOKEN &&
                   peek(tokens, position).type != lexer::FUNCTION &&
                   peek(tokens, position).type != lexer::FORMULA) {
                advance(tokens, position);
            }
        }
    }
}

} // namespace parser