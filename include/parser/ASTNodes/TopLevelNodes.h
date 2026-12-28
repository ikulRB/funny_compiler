#ifndef TOP_LEVEL_NODES_H
#define TOP_LEVEL_NODES_H

#include <cstdint>
#include <string>
#include <vector>
#include <utility>

#include "lexer.h"

#include "BaseNode.h"
#include "TypeNodes.h"
#include "BoolExprNodes.h"
#include "StatementNodes.h"

namespace parser {

struct TopLevelNode : ASTNode { virtual ~TopLevelNode() = default; };

struct LocalVar {
    std::string ident;
    TypeNode::Type type;
    uint32_t dims;
    bool isParam;
    bool isReturn;

    LocalVar(std::string ident, TypeNode::Type type, uint32_t dims, bool isParam, bool isReturn);

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(LocalVar, ident, type, dims, isParam, isReturn)
};

struct FunctionNode : TopLevelNode {
    std::string ident;
    std::vector<ParamNode*> params;
    BoolExprNode *requires_ = nullptr;
    std::vector<ParamNode*> returns;
    BoolExprNode *ensures = nullptr;
    std::vector<LocalVarNode*> uses;
    StatementNode *body = nullptr;

    std::vector<TypeNode::Type> returnTypes;
    std::vector<uint32_t> returnDims;
    std::vector<LocalVar> localTable;

    FunctionNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(TopLevelNode, FunctionNode, ident, params, requires_, returns, ensures, uses, body, returnTypes, returnDims, localTable);
};

struct FormulaNode : TopLevelNode {
    std::string ident;
    std::vector<ParamNode*> params;
    BoolExprNode *predicate = nullptr;

    std::vector<LocalVar> localTable;

    FormulaNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(TopLevelNode, FormulaNode, ident, params, predicate, localTable)
};

struct ModuleNode : ASTNode {
    std::vector<TopLevelNode*> nodes;

    ModuleNode(std::vector<lexer::Token> &tokens, size_t &position, ASTContext &context);

    SERIALIZE(ASTNode, ModuleNode, nodes)
};

} // namespace parser

#endif // TOP_LEVEL_NODES_H