#ifndef STATEMENT_NODES_H
#define STATEMENT_NODES_H

#include <cstdint>
#include <string>
#include <vector>
#include <utility>

#include "BaseNode.h"
#include "ExprNodes.h"
#include "BoolExprNodes.h"

namespace parser {

struct StatementNode : ASTNode {
    virtual ~StatementNode() = default;

    static StatementNode *create(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);
};

struct BlockNode : StatementNode {
    std::vector<StatementNode*> nodes;

    BlockNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(StatementNode, BlockNode, nodes)
};

struct AssignNode : StatementNode {
    std::vector<AssignableNode*> target;
    ExprNode *value = nullptr;

    bool isArrayUpdate = false;
    bool isArrayCopy = false;

    AssignNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(StatementNode, AssignNode, target, value, isArrayUpdate, isArrayCopy)
};

struct IfNode : StatementNode {
    BoolExprNode *condition = nullptr;
    StatementNode *thenNode = nullptr;
    StatementNode *elseNode = nullptr;

    IfNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(StatementNode, IfNode, condition, thenNode, elseNode)
};

struct WhileNode : StatementNode {
    BoolExprNode *condition = nullptr;
    BoolExprNode *invariant = nullptr;
    StatementNode *body = nullptr;

    WhileNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(StatementNode, WhileNode, condition, invariant, body)
};

struct AssertNode : StatementNode {
    BoolExprNode *predicate = nullptr;

    AssertNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(StatementNode, AssertNode, predicate)
};

struct AssumeNode : StatementNode {
    BoolExprNode *predicate = nullptr;

    AssumeNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(StatementNode, AssumeNode, predicate)
};

} // namespace parser

#endif // STATEMENT_NODES_H