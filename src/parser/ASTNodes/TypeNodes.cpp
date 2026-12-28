#include "ASTNodes/TypeNodes.h"

namespace parser {

TypeNode::TypeNode(std::vector<lexer::Token> &tokens, size_t &position) {
    init(peek(tokens, position), *this);

    if (peek(tokens, position).type == lexer::BOOL) {
        advance(tokens, position);
        type = BOOL;
        dims = 0;
        if (peek(tokens, position).type == lexer::LBRACKET) {
            advance(tokens, position);
            expect(tokens, position, lexer::RBRACKET, "]");
            type = ARRAY_INTEGER;
            dims = 1;
        }
        return;
    }

    expect(tokens, position, lexer::INT, "int");
    type = INTEGER;
    dims = 0;
    while (peek(tokens, position).type == lexer::LBRACKET) {
        advance(tokens, position);
        expect(tokens, position, lexer::RBRACKET, "]");
        dims++;
    }
    if (dims > 0) type = ARRAY_INTEGER;
}

ParamNode::ParamNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    ident = expect(tokens, position, lexer::IDENT).value;
    expect(tokens, position, lexer::COLON, ":");
    type = context.make<TypeNode>(tokens, position);
}

LocalVarNode::LocalVarNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context) {
    init(peek(tokens, position), *this);
    ident = expect(tokens, position, lexer::IDENT).value;

    if (peek(tokens, position).type == lexer::COLON) {
        advance(tokens, position);
        type = context.make<TypeNode>(tokens, position);
    }
}

} // namespace parser