#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <vector>

#include "dumper.h"
#include "analyzer.h"
#include "errors.h"
#include "symbolTable.h"
#include "slotTable.h"
#include "diagnostics.h"

namespace semantic {

std::vector<parser::TypeNode::Type> checkExpr(parser::ExprNode *node,
                                              const std::vector<Symbol> &table,
                                              const std::vector<parser::LocalVar> &localTable);
void checkBlock(parser::BlockNode *node, std::vector<Symbol> &table,
                std::vector<parser::LocalVar> &localTable);

parser::TypeNode::Type checkAssignable(parser::AssignableNode *node,
                                       const std::vector<Symbol> &table,
                                       const std::vector<parser::LocalVar> &localTable,
                                       uint32_t valueIndex = 0) {
    int32_t index = findSymbol(table, node->ident);
    if (index == -1) undefinedSymbolError(node);

    if (table[index].symbolType == SymbolType::FUNCTION ||
        table[index].symbolType == SymbolType::FORMULA)
        nonAssignableTypeError(node);

    node->slotIndex = findLocalVar(localTable, node->ident, table[index].valueTypes[0]);

    if (auto *array = dynamic_cast<parser::ArrayAccessNode*>(node)) {
        auto currentType = table[index].valueTypes[valueIndex];
        uint32_t currentDims = (valueIndex < table[index].valueDims.size())
            ? table[index].valueDims[valueIndex] : 0;

        if (currentType == parser::TypeNode::Type::UNDEF) {
            currentType = parser::TypeNode::Type::ARRAY_INTEGER;
            currentDims = static_cast<uint32_t>(array->indexes.size());
            const_cast<std::vector<Symbol>&>(table)[index].valueTypes[valueIndex] = currentType;
            if (valueIndex >= const_cast<std::vector<Symbol>&>(table)[index].valueDims.size())
                const_cast<std::vector<Symbol>&>(table)[index].valueDims.resize(valueIndex + 1, 0);
            const_cast<std::vector<Symbol>&>(table)[index].valueDims[valueIndex] = currentDims;
            int32_t slot = findLocalVar(localTable, node->ident, currentType);
            if (slot != -1) {
                const_cast<std::vector<parser::LocalVar>&>(localTable)[slot].type = currentType;
                const_cast<std::vector<parser::LocalVar>&>(localTable)[slot].dims = currentDims;
            }
        }

        for (parser::ExprNode *indexExpression : array->indexes) {
            if (checkExpr(indexExpression, table, localTable)[0] !=
                parser::TypeNode::Type::INTEGER)
                arrayIndexTypeError(array);
        }

        if (currentDims == 0 ||
            static_cast<uint32_t>(array->indexes.size()) > currentDims) {
            accessNotArrayError(array);
        }

        uint32_t resultDims = currentDims - static_cast<uint32_t>(array->indexes.size());
        node->types[0] = (resultDims > 0) ? parser::TypeNode::Type::ARRAY_INTEGER
                                          : parser::TypeNode::Type::INTEGER;
        node->dims = resultDims;
        return node->types[0];
    }

    node->types[valueIndex] = table[index].valueTypes[valueIndex];
    node->dims = (valueIndex < table[index].valueDims.size())
        ? table[index].valueDims[valueIndex] : 0;
    return node->types[valueIndex];
}

std::vector<parser::TypeNode::Type> checkCall(parser::CallNode *node,
                                              const std::vector<Symbol> &table,
                                              const std::vector<parser::LocalVar> &localTable) {
    int32_t index = findSymbol(table, node->ident);
    if (index == -1) undefinedSymbolError(node);

    if (table[index].symbolType != SymbolType::FUNCTION)
        notCollableSymbolError(node);

    std::vector<parser::TypeNode::Type> argsTypes;
    std::vector<uint32_t> argsDims;
    for (parser::ExprNode *argument : node->args) {
        argsTypes.push_back(checkExpr(argument, table, localTable)[0]);
        argsDims.push_back(argument->dims);
    }

    if (argsTypes != table[index].paramTypes)
        callSignatureError(node);

    if (node->ident != "length") {
        for (size_t argumentIndex = 0; argumentIndex < argsDims.size(); argumentIndex++) {
            uint32_t paramDims = (argumentIndex < table[index].paramDims.size())
                ? table[index].paramDims[argumentIndex] : 0;
            if (argsDims[argumentIndex] != paramDims) callSignatureError(node);
        }
    }

    node->dims = table[index].valueDims.empty() ? 0 : table[index].valueDims[0];
    return node->types = table[index].valueTypes;
}

void checkFormulaRef(parser::FormulaRefNode *node, const std::vector<Symbol> &table,
                     const std::vector<parser::LocalVar> &localTable) {
    int32_t index = findSymbol(table, node->ident);
    if (index == -1) undefinedSymbolError(node);

    if (table[index].symbolType != SymbolType::FORMULA)
        notReferenceableSymbolError(node);

    std::vector<parser::TypeNode::Type> argsTypes;
    std::vector<uint32_t> argsDims;
    for (parser::ExprNode *argument : node->args) {
        argsTypes.push_back(checkExpr(argument, table, localTable)[0]);
        argsDims.push_back(argument->dims);
    }

    if (argsTypes != table[index].paramTypes)
        formulaSignatureError(node);

    for (size_t argumentIndex = 0; argumentIndex < argsDims.size(); argumentIndex++) {
        uint32_t paramDims = (argumentIndex < table[index].paramDims.size())
            ? table[index].paramDims[argumentIndex] : 0;
        if (argsDims[argumentIndex] != paramDims) formulaSignatureError(node);
    }
}

std::vector<parser::TypeNode::Type> checkExpr(parser::ExprNode *node,
                                              const std::vector<Symbol> &table,
                                              const std::vector<parser::LocalVar> &localTable) {
    if (node == nullptr) return { parser::TypeNode::Type::INTEGER };

    if (dynamic_cast<parser::VarNode*>(node) ||
        dynamic_cast<parser::ArrayAccessNode*>(node)) {
        node->types[0] = checkAssignable(static_cast<parser::AssignableNode*>(node),
                                         table, localTable);
        return node->types;
    }
    if (dynamic_cast<parser::NumberNode*>(node)) {
        node->types[0] = parser::TypeNode::Type::INTEGER;
        node->dims = 0;
        return node->types;
    }
    if (dynamic_cast<parser::BoolNode*>(node)) {
        node->types[0] = parser::TypeNode::Type::BOOL;
        node->dims = 0;
        return node->types;
    }
    if (dynamic_cast<parser::ComparisonNode*>(node) ||
        dynamic_cast<parser::LogicNode*>(node)) {
        return { parser::TypeNode::Type::BOOL };
    }
    if (auto *binOp = dynamic_cast<parser::BinOpNode*>(node)) {
        if (checkExpr(binOp->left, table, localTable)[0] != parser::TypeNode::Type::INTEGER ||
            checkExpr(binOp->right, table, localTable)[0] != parser::TypeNode::Type::INTEGER)
            binOpSignatureError(binOp);
        node->types[0] = parser::TypeNode::Type::INTEGER;
        node->dims = 0;
        return node->types;
    }
    if (auto *unaryOp = dynamic_cast<parser::UnaryOpNode*>(node)) {
        if (checkExpr(unaryOp->operand, table, localTable)[0] !=
            parser::TypeNode::Type::INTEGER)
            unaryOpSignatureError(unaryOp);
        node->types[0] = parser::TypeNode::Type::INTEGER;
        node->dims = 0;
        return node->types;
    }
    if (auto *call = dynamic_cast<parser::CallNode*>(node)) {
        std::vector<parser::TypeNode::Type> types = checkCall(call, table, localTable);
        if (types.size() != 1) callReturnsSignatureError(call);
        return types;
    }
    unknownTypeError(node);
    return { parser::TypeNode::Type::INTEGER };
}

void checkBoolExpr(parser::BoolExprNode *node, const std::vector<Symbol> &table,
                   std::vector<parser::LocalVar> &localTable) {
    if (node == nullptr) return;

    if (auto *logic = dynamic_cast<parser::LogicNode*>(node)) {
        for (parser::BoolExprNode *operand : logic->operands)
            if (operand) checkBoolExpr(operand, table, localTable);
        return;
    } else if (auto *comparison = dynamic_cast<parser::ComparisonNode*>(node)) {
        parser::TypeNode::Type leftType = checkExpr(comparison->left, table, localTable)[0];
        parser::TypeNode::Type rightType = checkExpr(comparison->right, table, localTable)[0];
        if (leftType != rightType) comparisonOperandsTypesError(comparison);
        return;
    } else if (auto *quantifier = dynamic_cast<parser::QuantifierNode*>(node)) {
        std::vector<Symbol> copiedTable = table;
        addSymbol(quantifier->variable, copiedTable,
                  Symbol(quantifier->variable->ident, SymbolType::VAR,
                         quantifier->variable->type->type,
                         quantifier->variable->type->dims, true));
        addLocalVar(localTable, quantifier->variable, false, false);
        checkBoolExpr(quantifier->predicate, copiedTable, localTable);
        return;
    } else if (auto *formulaRef = dynamic_cast<parser::FormulaRefNode*>(node)) {
        checkFormulaRef(formulaRef, table, localTable);
        return;
    } else if (dynamic_cast<parser::BoolNode*>(node)) {
        return;
    }

    unknownTypeError(node);
}

void checkAssign(parser::AssignNode *node, std::vector<Symbol> &table,
                 std::vector<parser::LocalVar> &localTable) {
    if (node == nullptr) return;

    auto checkTypes = [&](parser::AssignableNode *target, int32_t targetIndex,
                          parser::TypeNode::Type targetType, uint32_t targetDims,
                          parser::TypeNode::Type valueType, uint32_t valueDims) {
        if (table[targetIndex].isParam)
            paramModificationError(target);

        if (targetType == parser::TypeNode::Type::UNDEF) {
            table[targetIndex].valueTypes[0] = valueType;
            if (table[targetIndex].valueDims.empty())
                table[targetIndex].valueDims.resize(1);
            table[targetIndex].valueDims[0] = valueDims;
            int32_t slot = findLocalVar(localTable, target->ident, valueType);
            if (slot != -1) {
                localTable[slot].type = valueType;
                localTable[slot].dims = valueDims;
            }
        } else if (targetType != valueType || targetDims != valueDims) {
            invalidValueTypeError(node);
        }

        target->types[0] = valueType;
        target->dims = valueDims;
        table[targetIndex].isInit = true;
    };

    size_t targetCount = node->target.size();

    if (targetCount != 1) {
        if (!dynamic_cast<parser::CallNode*>(node->value))
            badAssignSignatureError(node);

        parser::CallNode *call = static_cast<parser::CallNode*>(node->value);
        std::vector<parser::TypeNode::Type> types = checkCall(call, table, localTable);
        if (types.size() != targetCount)
            badAssignSignatureError(node);

        int32_t callIndex = findSymbol(table, call->ident);
        for (size_t targetPosition = 0; targetPosition < targetCount; targetPosition++) {
            parser::AssignableNode *target =
                static_cast<parser::AssignableNode*>(node->target[targetPosition]);
            int32_t targetIndex = findSymbol(table, target->ident);
            if (targetIndex == -1) undefinedSymbolError(target);
            parser::TypeNode::Type targetType = checkAssignable(target, table, localTable);
            uint32_t targetDims = target->dims;
            uint32_t valueDims = (callIndex != -1 &&
                                  targetPosition < table[callIndex].valueDims.size())
                ? table[callIndex].valueDims[targetPosition] : 0;
            checkTypes(target, targetIndex, targetType, targetDims,
                       types[targetPosition], valueDims);
        }
    } else {
        parser::TypeNode::Type valueType = checkExpr(node->value, table, localTable)[0];
        uint32_t valueDims = node->value->dims;
        parser::AssignableNode *target =
            static_cast<parser::AssignableNode*>(node->target[0]);
        parser::TypeNode::Type targetType = checkAssignable(target, table, localTable);
        uint32_t targetDims = target->dims;
        int32_t targetIndex = findSymbol(table, target->ident);
        checkTypes(target, targetIndex, targetType, targetDims, valueType, valueDims);

        if (dynamic_cast<parser::ArrayAccessNode*>(target)) node->isArrayUpdate = true;
        else if (valueDims > 0) node->isArrayCopy = true;
    }
}

void checkStatement(parser::StatementNode *node, std::vector<Symbol> &table,
                    std::vector<parser::LocalVar> &localTable) {
    if (node == nullptr) return;
    try {
        if (dynamic_cast<parser::BlockNode*>(node)) {
            checkBlock(static_cast<parser::BlockNode*>(node), table, localTable);
            return;
        } else if (dynamic_cast<parser::AssignNode*>(node)) {
            checkAssign(static_cast<parser::AssignNode*>(node), table, localTable);
            return;
        } else if (dynamic_cast<parser::IfNode*>(node)) {
            parser::IfNode *ifNode = static_cast<parser::IfNode*>(node);
            if (dynamic_cast<parser::FormulaRefNode*>(ifNode->condition))
                formulaRefInConditionError(ifNode->condition);
            checkBoolExpr(ifNode->condition, table, localTable);

            std::vector<Symbol> thenTable = table;
            if (ifNode->thenNode) {
                try { checkStatement(ifNode->thenNode, thenTable, localTable); }
                catch (diag::AbortNode&) {}
            }
            if (ifNode->elseNode) {
                std::vector<Symbol> elseTable = table;
                try { checkStatement(ifNode->elseNode, elseTable, localTable); }
                catch (diag::AbortNode&) {}
                for (size_t symbolIndex = 0; symbolIndex < table.size(); symbolIndex++)
                    if (thenTable[symbolIndex].isInit && elseTable[symbolIndex].isInit)
                        table[symbolIndex].isInit = true;
            }
            return;
        } else if (dynamic_cast<parser::WhileNode*>(node)) {
            parser::WhileNode *whileNode = static_cast<parser::WhileNode*>(node);
            if (dynamic_cast<parser::FormulaRefNode*>(whileNode->condition))
                formulaRefInConditionError(whileNode->condition);
            checkBoolExpr(whileNode->condition, table, localTable);
            if (whileNode->invariant) checkBoolExpr(whileNode->invariant, table, localTable);
            std::vector<Symbol> loopTable = table;
            if (whileNode->body) {
                try { checkStatement(whileNode->body, loopTable, localTable); }
                catch (diag::AbortNode&) {}
            }
            return;
        } else if (dynamic_cast<parser::AssertNode*>(node)) {
            checkBoolExpr(static_cast<parser::AssertNode*>(node)->predicate, table, localTable);
            return;
        } else if (dynamic_cast<parser::AssumeNode*>(node)) {
            checkBoolExpr(static_cast<parser::AssumeNode*>(node)->predicate, table, localTable);
            return;
        }
        unknownTypeError(node);
    } catch (diag::AbortNode&) {}
}

void checkBlock(parser::BlockNode *node, std::vector<Symbol> &table,
                std::vector<parser::LocalVar> &localTable) {
    if (node == nullptr) return;
    for (parser::StatementNode *statement : node->nodes)
        if (statement) checkStatement(statement, table, localTable);
}

void checkFunction(parser::FunctionNode *node, std::vector<Symbol> table,
                   const std::unordered_map<std::string, bool> &flags) {
    if (node == nullptr) return;

    for (parser::ParamNode *parameter : node->params) {
        if (parameter && parameter->type) {
            Symbol symbol(parameter->ident, SymbolType::VAR,
                          parameter->type->type, parameter->type->dims, true);
            symbol.isParam = true;
            symbol.isInit = true;
            addSymbol(parameter, table, symbol);
            addLocalVar(node->localTable, parameter, true, false);
        }
    }

    if (node->requires_) {
        try { checkBoolExpr(node->requires_, table, node->localTable); }
        catch (diag::AbortNode&) {}
    }

    for (parser::ParamNode *returnValue : node->returns) {
        if (returnValue && returnValue->type) {
            addSymbol(returnValue, table,
                      Symbol(returnValue->ident, SymbolType::VAR,
                             returnValue->type->type, returnValue->type->dims, false));
            addLocalVar(node->localTable, returnValue, false, true);
        }
    }

    if (node->ensures) {
        try { checkBoolExpr(node->ensures, table, node->localTable); }
        catch (diag::AbortNode&) {}
    }

    for (parser::LocalVarNode *local : node->uses) {
        if (local != nullptr) {
            parser::TypeNode::Type type = (local->type != nullptr)
                ? local->type->type : parser::TypeNode::Type::UNDEF;
            uint32_t dims = (local->type != nullptr) ? local->type->dims : 0;
            addSymbol(local, table, Symbol(local->ident, SymbolType::VAR, type, dims, false));
            addLocalVar(node->localTable, local, false, false);
        }
    }

    if (node->body) {
        try { checkStatement(node->body, table, node->localTable); }
        catch (diag::AbortNode&) {}
    }

    for (parser::ParamNode *returnValue : node->returns) {
        if (returnValue) {
            int32_t index = findSymbol(table, returnValue->ident);
            if (index != -1 && !table[index].isInit)
                uninitializedReturnWarning(returnValue, flags);
        }
    }
}

void checkFormula(parser::FormulaNode *node, std::vector<Symbol> table) {
    if (node == nullptr) return;

    for (parser::ParamNode *parameter : node->params) {
        if (parameter && parameter->type) {
            addSymbol(parameter, table,
                      Symbol(parameter->ident, SymbolType::VAR,
                             parameter->type->type, parameter->type->dims, true));
            addLocalVar(node->localTable, parameter, true, false);
        }
    }

    try { checkBoolExpr(node->predicate, table, node->localTable); }
    catch (diag::AbortNode&) {}
}

void checkModule(parser::ModuleNode *module,
                 const std::unordered_map<std::string, bool> &flags,
                 std::string dumpPrefix) {
    if (module == nullptr) return;
    std::vector<Symbol> table;
    initTable(table);

    for (parser::TopLevelNode *node : module->nodes) {
        if (node == nullptr) continue;
        try {
            if (dynamic_cast<parser::FunctionNode*>(node)) {
                parser::FunctionNode *function = static_cast<parser::FunctionNode*>(node);
                std::vector<parser::TypeNode::Type> returnTypes;
                std::vector<uint32_t> returnDims;
                for (parser::ParamNode *returnValue : function->returns) {
                    returnTypes.push_back(returnValue->type->type);
                    returnDims.push_back(returnValue->type->dims);
                }
                function->returnTypes = returnTypes;
                function->returnDims = returnDims;
                Symbol symbol(function->ident, SymbolType::FUNCTION, returnTypes);
                symbol.valueDims = returnDims;
                for (parser::ParamNode *parameter : function->params) {
                    symbol.paramTypes.push_back(parameter->type->type);
                    symbol.paramDims.push_back(parameter->type->dims);
                }
                addSymbol(function, table, symbol);
            } else if (dynamic_cast<parser::FormulaNode*>(node)) {
                parser::FormulaNode *formula = static_cast<parser::FormulaNode*>(node);
                Symbol symbol(formula->ident, SymbolType::FORMULA);
                for (parser::ParamNode *parameter : formula->params) {
                    symbol.paramTypes.push_back(parameter->type->type);
                    symbol.paramDims.push_back(parameter->type->dims);
                }
                addSymbol(formula, table, symbol);
            }
        } catch (diag::AbortNode&) {}
    }

    for (parser::TopLevelNode *node : module->nodes) {
        if (node == nullptr) continue;
        if (dynamic_cast<parser::FunctionNode*>(node))
            checkFunction(static_cast<parser::FunctionNode*>(node), table, flags);
        else if (dynamic_cast<parser::FormulaNode*>(node))
            checkFormula(static_cast<parser::FormulaNode*>(node), table);
    }

    if (flags.at("-log")) saveASTDump(module, "AAST", dumpPrefix);
}

} // namespace semantic