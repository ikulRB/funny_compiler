#include "ASTNodes/TypeNodes.h"

namespace parser {

TypeNode::TypeNode(std::vector<lexer::Token> &tokens, unsigned &pos) {
    init(peek(tokens, pos), *this);
    expect(tokens, pos, lexer::INT, "int");

    if (peek(tokens, pos).type == lexer::LBRACKET) {
        advance(tokens, pos);
        expect(tokens, pos, lexer::RBRACKET, "]");
        type = ARRAY_INTEGER;
    }
    else type = INTEGER;
}

ParamNode::ParamNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    ident = expect(tokens, pos, lexer::IDENT).value;
    expect(tokens, pos, lexer::COLON, ":");
    type = ctx.make<TypeNode>(tokens, pos);
}

LocalVarNode::LocalVarNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx) {
    init(peek(tokens, pos), *this);
    ident = expect(tokens, pos, lexer::IDENT).value;

    if (peek(tokens, pos).type == lexer::COLON) {
        advance(tokens, pos);
        type = ctx.make<TypeNode>(tokens, pos);
    }
}

} // namespace parser