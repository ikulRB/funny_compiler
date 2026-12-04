#ifndef EXPR_NODES_H
#define EXPR_NODES_H

#include <string>
#include <vector>
#include <utility>

#include "BaseNode.h"
#include "TypeNodes.h"

namespace parser {

struct ExprNode : ASTNode { 
    TypeNode::Type type = TypeNode::Type::UNDEF;

    virtual ~ExprNode() = default; 

    static ExprNode *create(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx);

    SERIALIZE(ASTNode, ExprNode, type)
};

struct AssignableNode : ExprNode { 
    std::string ident;
    int slotIndex = -1;

    virtual ~AssignableNode() = default; 
    static AssignableNode *create(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx);

    SERIALIZE(ExprNode, AssignableNode, ident, slotIndex)
};

struct VarNode : AssignableNode {
    VarNode(std::vector<lexer::Token> &tokens, unsigned &pos);

    SERIALIZE_EMPTY(AssignableNode, VarNode)
};

struct ArrayAccessNode : AssignableNode {
    std::vector<ExprNode*> indexes;

    ArrayAccessNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx);

    SERIALIZE(AssignableNode, ArrayAccessNode, indexes)
};

struct NumberNode : ExprNode {
    unsigned value;

    NumberNode(std::vector<lexer::Token> &tokens, unsigned &pos);

    SERIALIZE(ExprNode, NumberNode, value)
};

struct BinOpNode : ExprNode {
    char op;
    ExprNode *left  = nullptr;
    ExprNode *right = nullptr;

    BinOpNode(std::vector<lexer::Token> &tokens, unsigned &pos, char op, ExprNode *left, ExprNode *right);

    SERIALIZE(ExprNode, BinOpNode, op, left, right)
};

struct UnaryOpNode : ExprNode {
    char op;
    ExprNode *operand = nullptr;

    UnaryOpNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx);

    SERIALIZE(ExprNode, UnaryOpNode, op, operand)
};

struct CallNode : ExprNode {
    std::string ident;
    std::vector<ExprNode*> args;

    CallNode(std::vector<lexer::Token> &tokens, unsigned &pos, ASTContext &ctx);

    SERIALIZE(ExprNode, CallNode, ident, args)
};

} // namespace parser

#endif //EXPR_NODES_H