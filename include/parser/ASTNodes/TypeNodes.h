#ifndef TYPE_NODES_H
#define TYPE_NODES_H

#include <string>
#include <utility>

#include "BaseNode.h"

namespace parser {

struct TypeNode : ASTNode {
    enum Type { UNDEF, INTEGER, ARRAY_INTEGER };
    Type type;

    TypeNode(std::vector<lexer::Token> &tokens, unsigned &pos);

    SERIALIZE(ASTNode, TypeNode, type)
};

struct ParamNode : ASTNode {
    std::string ident;
    TypeNode *type = nullptr;

    int slotIndex = -1;

    ParamNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx);

    SERIALIZE(ASTNode, ParamNode, ident, type, slotIndex)
};

struct LocalVarNode : ASTNode {
    std::string ident;
    TypeNode *type = nullptr;

    int slotIndex = -1;

    LocalVarNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx);

    SERIALIZE(ASTNode, LocalVarNode, ident, type, slotIndex)
};

} // namespace parser

#endif //TYPE_NODES_H