#ifndef BOOL_EXPR_NODES_H
#define BOOL_EXPR_NODES_H

#include <cstdint>
#include <string>
#include <vector>
#include <utility>

#include "BaseNode.h"
#include "TypeNodes.h"
#include "ExprNodes.h"

namespace parser {

struct BoolExprNode : ASTNode {
    virtual ~BoolExprNode() = default;

    static BoolExprNode *create(std::vector<lexer::Token> &tokens, size_t &position,
                                ASTContext &context, bool allowQuantifiers);
};

struct BoolNode : BoolExprNode {
    bool value;

    BoolNode(std::vector<lexer::Token> &tokens, size_t &position, bool value);

    SERIALIZE(BoolExprNode, BoolNode, value)
};

struct LogicNode : BoolExprNode {
    enum LogicOperator { NOT, AND, OR, IMPLICATION };
    LogicOperator op;
    std::vector<BoolExprNode*> operands;

    LogicNode(std::vector<lexer::Token> &tokens, size_t &position, LogicOperator op, BoolExprNode *operand);
    LogicNode(std::vector<lexer::Token> &tokens, size_t &position, LogicOperator op,
              BoolExprNode *left, BoolExprNode *right);

    SERIALIZE(BoolExprNode, LogicNode, op, operands)
};

struct ComparisonNode : BoolExprNode {
    enum CompareOperator { EQ, NEQ, LT, LE, GT, GE };
    CompareOperator op;
    ExprNode *left  = nullptr;
    ExprNode *right = nullptr;

    ComparisonNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(BoolExprNode, ComparisonNode, op, left, right)
};

struct QuantifierNode : BoolExprNode {
    enum Quantifier { EXISTS, FORALL };
    Quantifier quantifier;
    ParamNode *variable = nullptr;
    BoolExprNode *predicate = nullptr;

    QuantifierNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(BoolExprNode, QuantifierNode, quantifier, variable, predicate)
};

struct FormulaRefNode : BoolExprNode {
    std::string ident;
    std::vector<ExprNode*> args;

    FormulaRefNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(BoolExprNode, FormulaRefNode, ident, args)
};

} // namespace parser

#endif // BOOL_EXPR_NODES_H