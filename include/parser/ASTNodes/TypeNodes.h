#ifndef TYPE_NODES_H
#define TYPE_NODES_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "BaseNode.h"

namespace parser {

struct TypeNode : ASTNode {
    enum Type { UNDEF, INTEGER, BOOL, ARRAY_INTEGER };
    Type type = Type::UNDEF;
    uint32_t dims = 0;

    TypeNode(std::vector<lexer::Token> &tokens, size_t &position);

    SERIALIZE(ASTNode, TypeNode, type, dims)
};

struct ParamNode : ASTNode {
    std::string ident;
    TypeNode *type = nullptr;
    int32_t slotIndex = -1;

    ParamNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(ASTNode, ParamNode, ident, type, slotIndex)
};

struct LocalVarNode : ASTNode {
    std::string ident;
    TypeNode *type = nullptr;
    int32_t slotIndex = -1;

    LocalVarNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(ASTNode, LocalVarNode, ident, type, slotIndex)
};

} // namespace parser

#endif // TYPE_NODES_H