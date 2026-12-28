#ifndef EXPR_NODES_H
#define EXPR_NODES_H

#include <cstdint>
#include <string>
#include <vector>
#include <utility>

#include "BaseNode.h"
#include "TypeNodes.h"

namespace parser {

struct ExprNode : ASTNode {
    std::vector<TypeNode::Type> types = { TypeNode::Type::UNDEF };
    uint32_t dims = 0;

    virtual ~ExprNode() = default;

    static ExprNode *create(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(ASTNode, ExprNode, types, dims)
};

struct AssignableNode : ExprNode {
    std::string ident;
    int32_t slotIndex = -1;

    virtual ~AssignableNode() = default;
    static AssignableNode *create(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(ExprNode, AssignableNode, ident, slotIndex)
};

struct VarNode : AssignableNode {
    VarNode(std::vector<lexer::Token> &tokens, size_t &position);

    SERIALIZE_EMPTY(AssignableNode, VarNode)
};

struct ArrayAccessNode : AssignableNode {
    std::vector<ExprNode*> indexes;

    ArrayAccessNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(AssignableNode, ArrayAccessNode, indexes)
};

struct NumberNode : ExprNode {
    uint32_t value;

    NumberNode(std::vector<lexer::Token> &tokens, size_t &position);

    SERIALIZE(ExprNode, NumberNode, value)
};

struct BinOpNode : ExprNode {
    char op;
    ExprNode *left  = nullptr;
    ExprNode *right = nullptr;

    BinOpNode(std::vector<lexer::Token> &tokens, size_t &position, char op,
              ExprNode *left, ExprNode *right);

    SERIALIZE(ExprNode, BinOpNode, op, left, right)
};

struct UnaryOpNode : ExprNode {
    char op;
    ExprNode *operand = nullptr;

    UnaryOpNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(ExprNode, UnaryOpNode, op, operand)
};

struct CallNode : ExprNode {
    std::string ident;
    std::vector<ExprNode*> args;

    CallNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(ExprNode, CallNode, ident, args)
};

} // namespace parser

#endif // EXPR_NODES_H