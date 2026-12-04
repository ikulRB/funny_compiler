#include "analyzer.h"

#include <stdexcept>
#include <typeinfo>
#include <vector>
#include <string>

namespace semantic {

void undefinedSymbolError(parser::ASTNode *node) {
    throw std::runtime_error("UndefinedSymbolError: at " + std::to_string(node->line) + ":" +
                             std::to_string(node->column) + ". Symbol does not exist in this scope");
}

void redefinitionError(parser::ASTNode *node) {
    throw std::runtime_error("RedefinitionError: at " + std::to_string(node->line) + ":" +
                             std::to_string(node->column) + ". Symbol already exists");
}

void unknownTypeError(parser::ASTNode *node) {
    throw std::runtime_error("UnknownTypeError: at " + std::to_string(node->line) + ":" +
                              std::to_string(node->column) + ". Unknown type");
}

void badAssignSignatureError(parser::AssignNode *node) {
    throw std::runtime_error("BadAssignSignatureError: at " + std::to_string(node->line) + ":" +
                             std::to_string(node->column) + ". Different counts of targets and values");
}

void callSignatureError(parser::CallNode *node) {
    throw std::runtime_error("CallSignatureError: at " + std::to_string(node->line) + ":" +
                             std::to_string(node->column) + ". Function \"" + node->ident +
                             "\" has other signature");
}

void formulaRefInConditionError(parser::BoolExprNode *node) {
    throw std::runtime_error("formulaRefInConditionError: at " + std::to_string(node->line) + ":" +
                              std::to_string(node->column) + ". Formula reference can not be in condition");
}

void formulaSignatureError(parser::FormulaRefNode *node) {
    throw std::runtime_error("FormulaSignatureError: at " + std::to_string(node->line) + ":" +
                              std::to_string(node->column) + ". Formula \"" + node->ident +
                              "\" has other signature");
}

void invalidValueTypeError(parser::AssignNode *node) {
    throw std::runtime_error("InvalidValueTypeError: at " + std::to_string(node->line) + ":" +
                              std::to_string(node->column) + ". Value type mismatch");
}

void nonAssignableTypeError(parser::AssignableNode *node) {
    throw std::runtime_error("nonAssignableTypeError: at " + std::to_string(node->line) + ":" +
                              std::to_string(node->column) + ". This type is not assignable");
}

void accessNotArrayError(parser::ArrayAccessNode *node) {
    throw std::runtime_error("ArrayIndexTypeError: at " + std::to_string(node->line) + ":" +
                              std::to_string(node->column) + ". Operator [] can be applied only to array");
}

void arrayIndexTypeError(parser::ArrayAccessNode *node) {
    throw std::runtime_error("ArrayIndexTypeError: at " + std::to_string(node->line) + ":" +
                              std::to_string(node->column) + ". Array index must be int");
}

void comparisonOperandsTypesError(parser::ComparisonNode *node) {
    throw std::runtime_error("ComparisonOperandsTypesError: at " + std::to_string(node->line) + ":" +
                              std::to_string(node->column) + ". Operator == can be only between equal types");
}

void binOpSignatureError(parser::BinOpNode *node) {
    throw std::runtime_error("BinOpSignatureError: at " + std::to_string(node->line) + ":" +
                              std::to_string(node->column) + ". Operator \"" + node->op +
                              "\" can be only between int and int");
}

void unaryOpSignatureError(parser::UnaryOpNode *node) {
    throw std::runtime_error("UnaryOpSignatureError: at " + std::to_string(node->line) + ":" +
                              std::to_string(node->column) + ". Operator \"" + node->op +
                              "\" can be only before int");
}

void callReturnsSignatureError(parser::CallNode *node) {
    throw std::runtime_error("CallReturnsSignatureError: at " + std::to_string(node->line) + ":" +
                              std::to_string(node->column) + ". In expression function \""
                              + node->ident + "\" must returns one value");
}

void paramModificationError(parser::AssignableNode *node) {
    throw std::runtime_error("ParamModificationError: at " + std::to_string(node->line) + ":" +
                             std::to_string(node->column) + ". Cannot modify function parameter \"" +
                             node->ident + "\"");
}

void uninitializedReturnError(parser::ParamNode *node) {
    throw std::runtime_error("UninitializedReturnError: at " + std::to_string(node->line) + ":" +
                             std::to_string(node->column) + ". Return variable \"" + node->ident +
                             "\" is not initialized");
}

int findLocalVar(const std::vector<parser::LocalVar> &localTable, const std::string &ident, parser::TypeNode::Type type) {
    for (unsigned i = 0; i < localTable.size(); i++)
        if (localTable[i].ident == ident && (localTable[i].type == type || localTable[i].type == parser::TypeNode::Type::UNDEF))
            return i;
    return -1;
}

int addLocalVar(std::vector<parser::LocalVar> &localTable, parser::ASTNode *node,
                bool isParam, bool isReturn) {
    parser::TypeNode::Type type = parser::TypeNode::Type::UNDEF;
    std::string ident;
    int *slotPtr = nullptr;

    if (auto *tmp = dynamic_cast<parser::AssignableNode*>(node)) {
        ident = tmp->ident;
        slotPtr = &tmp->slotIndex;
    } else if (auto *tmp = dynamic_cast<parser::ParamNode*>(node)) {
        ident = tmp->ident;
        slotPtr = &tmp->slotIndex;
        if (tmp->type) type = tmp->type->type;
    } else if (auto *tmp = dynamic_cast<parser::LocalVarNode*>(node)) {
        ident = tmp->ident;
        slotPtr = &tmp->slotIndex;
        if (tmp->type) type = tmp->type->type;
    } else {
        throw std::runtime_error("Invalid local var type");
    }

    int slot = findLocalVar(localTable, ident, type);
    if (slot == -1) {
        slot = static_cast<int>(localTable.size());
        localTable.emplace_back(ident, type, isParam, isReturn);
    }
    if (slotPtr) *slotPtr = slot;
    return slot;
}

int findSymbol(const std::vector<Symbol> &table, const std::string &ident) {
    unsigned size = table.size();
    for (unsigned i = 0; i < size; i++)
        if (table[i].ident == ident) return i;

    return -1;
}

void addSymbol(parser::ASTNode *node, std::vector<Symbol> &table, const Symbol &symbol) {
    if (findSymbol(table, symbol.ident) == -1)
        table.push_back(symbol);
    else redefinitionError(node);
}

parser::TypeNode::Type checkExpr(parser::ExprNode *node, const std::vector<Symbol> &table,
                                 const std::vector<parser::LocalVar> &localTable);
void checkBlock(parser::BlockNode *node, std::vector<Symbol> &table, std::vector<parser::LocalVar> &localTable);

parser::TypeNode::Type checkAssignable(parser::AssignableNode *node, const std::vector<Symbol> &table,
                                       const std::vector<parser::LocalVar> &localTable) {
    int index = findSymbol(table, node->ident);
    if (index == -1) undefinedSymbolError(node);

    if (table[index].symbolType == SymbolType::FUNCTION || table[index].symbolType == SymbolType::FORMULA)
        nonAssignableTypeError(node);

    node->slotIndex = findLocalVar(localTable, node->ident, table[index].valueTypes[0]);

    if (auto *array = dynamic_cast<parser::ArrayAccessNode*>(node)) {
        if (table[index].valueTypes[0] != parser::TypeNode::Type::ARRAY_INTEGER)
            accessNotArrayError(array);

        for (parser::ExprNode *i : array->indexes) {
            if (checkExpr(i, table, localTable) != parser::TypeNode::Type::INTEGER)
                arrayIndexTypeError(array);
        }
        node->type = (array->indexes.size() > 1) ? parser::TypeNode::Type::ARRAY_INTEGER
                                                 : parser::TypeNode::Type::INTEGER;
        return node->type;
    }

    node->type = table[index].valueTypes[0];
    return node->type;
}

std::vector<parser::TypeNode::Type> checkCall(parser::CallNode *node, const std::vector<Symbol> &table,
                                              const std::vector<parser::LocalVar> &localTable) {
    if (node == nullptr) return {};
    
    int index = findSymbol(table, node->ident);
    if (index == -1) undefinedSymbolError(node);

    std::vector<parser::TypeNode::Type> argsTypes;
    for (parser::ExprNode *arg : node->args)
        argsTypes.push_back(checkExpr(arg, table, localTable));

    if (argsTypes != table[index].paramTypes)
        callSignatureError(node);

    return table[index].valueTypes;
}

parser::TypeNode::Type checkExpr(parser::ExprNode *node, const std::vector<Symbol> &table,
                                 const std::vector<parser::LocalVar> &localTable) {
    if (node == nullptr) return parser::TypeNode::Type::INTEGER;

    if (dynamic_cast<parser::VarNode*>(node) || dynamic_cast<parser::ArrayAccessNode*>(node))
        return node->type = checkAssignable((parser::AssignableNode*)node, table, localTable);
    
    if (dynamic_cast<parser::NumberNode*>(node))
        return node->type = parser::TypeNode::Type::INTEGER;
    
    if (auto *bin = dynamic_cast<parser::BinOpNode*>(node)) {
        if (checkExpr(bin->left, table, localTable) != parser::TypeNode::Type::INTEGER ||
            checkExpr(bin->right, table, localTable) != parser::TypeNode::Type::INTEGER) {
            binOpSignatureError(bin);
        }
        return node->type = parser::TypeNode::Type::INTEGER;
    }

    if (auto *un = dynamic_cast<parser::UnaryOpNode*>(node)) {
        if (checkExpr(un->operand, table, localTable) != parser::TypeNode::Type::INTEGER)
            unaryOpSignatureError(un);
        return node->type = parser::TypeNode::Type::INTEGER;
    }

    if (auto *call = dynamic_cast<parser::CallNode*>(node)) {
        std::vector<parser::TypeNode::Type> types = checkCall(call, table, localTable);
        if (types.size() != 1) 
            callReturnsSignatureError(call);
        return node->type = types[0];
    }
    
    unknownTypeError(node);
    return node->type = parser::TypeNode::Type::INTEGER;
}

void checkBoolExpr(parser::BoolExprNode *node, const std::vector<Symbol> &table,
                   std::vector<parser::LocalVar> &localTable) {
    if (node == nullptr) return;

    if (auto *logic = dynamic_cast<parser::LogicNode*>(node)) {
        for (parser::BoolExprNode *op : logic->operands) {
            if (op) checkBoolExpr(op, table, localTable);
        }
        return;
    }

    else if (auto *comp = dynamic_cast<parser::ComparisonNode*>(node)) {
        parser::TypeNode::Type leftType = checkExpr(comp->left, table, localTable);
        parser::TypeNode::Type rightType = checkExpr(comp->right, table, localTable);
        if (leftType != rightType) comparisonOperandsTypesError(comp);
        return;
    }

    else if (auto *q = dynamic_cast<parser::QuantifierNode*>(node)) {
        std::vector<Symbol> copiedTable = table;
        addSymbol(q->var, copiedTable, Symbol(q->var->ident, SymbolType::VAR, q->var->type->type, true));
        addLocalVar(localTable, q->var, false, false);
        
        checkBoolExpr(q->predicate, copiedTable, localTable);
        return;
    }

    else if (auto *ref = dynamic_cast<parser::FormulaRefNode*>(node)) {
        int index = findSymbol(table, ref->ident);
        if (index == -1) undefinedSymbolError(ref);

        std::vector<parser::TypeNode::Type> argsTypes;
        for (parser::ExprNode *arg : ref->args)
            argsTypes.push_back(checkExpr(arg, table, localTable));

        if (argsTypes != table[index].paramTypes)
            formulaSignatureError(ref);
        return;
    }

    else if (dynamic_cast<parser::BoolNode*>(node)) return;
    
    unknownTypeError(node);
}

void checkAssign(parser::AssignNode *node, std::vector<Symbol> &table,
                 std::vector<parser::LocalVar> &localTable) {
    if (node == nullptr) return;

    auto checkTypes = [&](parser::AssignableNode *target, int targetIndex,
                          parser::TypeNode::Type targetType, parser::TypeNode::Type valueType) {
        if (table[targetIndex].isParam) 
            paramModificationError(target);

        if (targetType == parser::TypeNode::Type::UNDEF) {
            table[targetIndex].valueTypes[0] = valueType;
            int slot = findLocalVar(localTable, target->ident, valueType);
            if (slot != -1) localTable[slot].type = valueType;
        } else if (targetType != valueType) {
            invalidValueTypeError(node);
        }
        target->type = valueType;
        table[targetIndex].isInit = true;
    };

    unsigned size = node->target.size();
    
    if (size != 1) {
        if (!dynamic_cast<parser::CallNode*>(node->value))
            badAssignSignatureError(node);
        
        parser::CallNode *call = (parser::CallNode*)node->value;
        std::vector<parser::TypeNode::Type> types = checkCall(call, table, localTable);
        
        if (types.size() != size)
            badAssignSignatureError(node);
        
        for (unsigned i = 0; i < size; i++) {
            parser::AssignableNode *target = (parser::AssignableNode*)node->target[i];
            int targetIndex = findSymbol(table, target->ident);

            if (targetIndex == -1) {
                if (dynamic_cast<parser::ArrayAccessNode*>(target))
                    undefinedSymbolError(target);
                
                Symbol sym(target->ident, SymbolType::VAR, types[i], false);
                sym.isInit = true;
                addSymbol(target, table, sym);
                addLocalVar(localTable, target, false, false);
                int slot = findLocalVar(localTable, target->ident, types[i]);
                if (slot != -1) localTable[slot].type = types[i];
                target->type = types[i];
            } else {
                parser::TypeNode::Type targetType = checkAssignable(target, table, localTable);
                checkTypes(target, targetIndex, targetType, types[i]);
            }
        }
    } else {
        parser::TypeNode::Type valueType = checkExpr(node->value, table, localTable);
        parser::AssignableNode *target = (parser::AssignableNode*)node->target[0];
        parser::TypeNode::Type targetType = checkAssignable(target, table, localTable);
        
        int targetIndex = findSymbol(table, target->ident);
        checkTypes(target, targetIndex, targetType, valueType);

        if (dynamic_cast<parser::ArrayAccessNode*>(target))
            node->isArrayUpdate = true;
        else if (valueType == parser::TypeNode::Type::ARRAY_INTEGER)
            node->isArrayCopy = true;
    }
}

void checkStatement(parser::StatementNode *node, std::vector<Symbol> &table,
                    std::vector<parser::LocalVar> &localTable) {
    if (node == nullptr) return;

    if (dynamic_cast<parser::BlockNode*>(node)) {
        checkBlock((parser::BlockNode*)node, table, localTable);
        return;
    }
        
    else if (dynamic_cast<parser::AssignNode*>(node)) {
        checkAssign((parser::AssignNode*)node, table, localTable);
        return;
    }

    else if (dynamic_cast<parser::IfNode*>(node)) {
        parser::IfNode *ifNode = (parser::IfNode*)node;
        if (dynamic_cast<parser::FormulaRefNode*>(ifNode->condition))
            formulaRefInConditionError(ifNode->condition);
        checkBoolExpr(ifNode->condition, table, localTable);

        std::vector<Symbol> thenTable = table;
        if (ifNode->thenNode) 
            checkStatement(ifNode->thenNode, thenTable, localTable);

        if (ifNode->elseNode) {
            std::vector<Symbol> elseTable = table;
            checkStatement(ifNode->elseNode, elseTable, localTable);

            for (size_t i = 0; i < table.size(); i++)
                if (thenTable[i].isInit && elseTable[i].isInit)
                    table[i].isInit = true;
        }
        return;
    }

    else if (dynamic_cast<parser::WhileNode*>(node)) {
        parser::WhileNode *whileNode = (parser::WhileNode*)node;
        if (dynamic_cast<parser::FormulaRefNode*>(whileNode->condition))
            formulaRefInConditionError(whileNode->condition);
        checkBoolExpr(whileNode->condition, table, localTable);

        if (whileNode->invariant) 
            checkBoolExpr(whileNode->invariant, table, localTable);

        std::vector<Symbol> loopTable = table;
        if (whileNode->body)
            checkStatement(whileNode->body, loopTable, localTable);

        return;
    }

    else if (dynamic_cast<parser::AssertNode*>(node)) {
        checkBoolExpr(((parser::AssertNode*)node)->predicate, table, localTable);
        return;
    }

    else if (dynamic_cast<parser::AssumeNode*>(node)) {
        checkBoolExpr(((parser::AssumeNode*)node)->predicate, table, localTable);
        return;
    }
    
    unknownTypeError(node);
}

void checkBlock(parser::BlockNode *node, std::vector<Symbol> &table,
                std::vector<parser::LocalVar> &localTable) {
    if (node == nullptr) return;
    for (parser::StatementNode *stmt : node->nodes)
        if (stmt) checkStatement(stmt, table, localTable);
}

void checkFunction(parser::FunctionNode *node, std::vector<Symbol> table) {
    if (node == nullptr) return;

    for (parser::ParamNode *var : node->params) {
        if (var && var->type) {
            Symbol sym(var->ident, SymbolType::VAR, var->type->type, true);
            sym.isParam = true;
            sym.isInit = true;
            addSymbol(var, table, sym);
            addLocalVar(node->localTable, var, true, false);
        }
    }
    
    if (node->requires_) checkBoolExpr(node->requires_, table, node->localTable);

    for (parser::ParamNode *var : node->returns) {
        if (var && var->type) {
            addSymbol(var, table, Symbol(var->ident, SymbolType::VAR, var->type->type, false));
            addLocalVar(node->localTable, var, false, true);
        }
    }

    if (node->ensures) checkBoolExpr(node->ensures, table, node->localTable);

    for (parser::LocalVarNode *var : node->uses) {
        if (var != nullptr) {
            parser::TypeNode::Type type;
            if (var->type != nullptr) type = var->type->type;
            else type = parser::TypeNode::Type::UNDEF;
            addSymbol(var, table, Symbol(var->ident, SymbolType::VAR, type, false));
            addLocalVar(node->localTable, var, false, false);
        }
    }

    if (node->body) checkStatement(node->body, table, node->localTable);

    for (parser::ParamNode *var : node->returns) {
        if (var) {
            int index = findSymbol(table, var->ident);
            if (index != -1 && !table[index].isInit)
                uninitializedReturnError(var);
        }
    }
}

void checkFormula(parser::FormulaNode *node, std::vector<Symbol> table) {
    if (node == nullptr) return;

    for (parser::ParamNode *var : node->params) {
        if (var && var->type) {
            addSymbol(var, table, Symbol(var->ident, SymbolType::VAR, var->type->type, true));
            addLocalVar(node->localTable, var, true, false);
        }
    }

    checkBoolExpr(node->predicate, table, node->localTable);
}

void checkModule(parser::ModuleNode *module) {
    if (module == nullptr) return;
    std::vector<Symbol> table;

    for (parser::TopLevelNode *node : module->nodes) {
        if (node == nullptr) continue;
        if (dynamic_cast<parser::FunctionNode*>(node)) {
            parser::FunctionNode *func = (parser::FunctionNode*)node;

            std::vector<parser::TypeNode::Type> returnTypes;
            for (parser::ParamNode *r : func->returns)
                returnTypes.push_back(r->type->type);

            func->returnTypes = returnTypes;

            Symbol sym(func->ident, SymbolType::FUNCTION, returnTypes);
            for (parser::ParamNode *p : func->params)
                sym.paramTypes.push_back(p->type->type);

            addSymbol(func, table, sym);
        }

        else if (dynamic_cast<parser::FormulaNode*>(node)) {
            parser::FormulaNode *formula = (parser::FormulaNode*)node;
            Symbol sym(formula->ident, SymbolType::FORMULA);

            for (parser::ParamNode *p : formula->params)
                sym.paramTypes.push_back(p->type->type);

            addSymbol(formula, table, sym);
        }
    }

    for (parser::TopLevelNode *node : module->nodes) {
        if (node == nullptr) continue;
        if (dynamic_cast<parser::FunctionNode*>(node))
            checkFunction((parser::FunctionNode*)node, table);
        else if (dynamic_cast<parser::FormulaNode*>(node))
            checkFormula((parser::FormulaNode*)node, table);
    }
}

} // namespace semantic
