#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "TopLevelNodes.h"
#include "slotTable.h"

namespace semantic {

int32_t findLocalVar(const std::vector<parser::LocalVar> &localTable,
                     const std::string &ident, parser::TypeNode::Type type) {
    for (size_t index = 0; index < localTable.size(); index++)
        if (localTable[index].ident == ident &&
            (localTable[index].type == type ||
             localTable[index].type == parser::TypeNode::Type::UNDEF))
            return static_cast<int32_t>(index);
    return -1;
}

int32_t addLocalVar(std::vector<parser::LocalVar> &localTable, parser::ASTNode *node,
                    bool isParam, bool isReturn) {
    parser::TypeNode::Type type = parser::TypeNode::Type::UNDEF;
    uint32_t dims = 0;
    std::string ident;
    int32_t *slotPointer = nullptr;

    if (auto *assignable = dynamic_cast<parser::AssignableNode*>(node)) {
        ident = assignable->ident;
        slotPointer = &assignable->slotIndex;
    } else if (auto *parameter = dynamic_cast<parser::ParamNode*>(node)) {
        ident = parameter->ident;
        slotPointer = &parameter->slotIndex;
        if (parameter->type) {
            type = parameter->type->type;
            dims = parameter->type->dims;
        }
    } else if (auto *local = dynamic_cast<parser::LocalVarNode*>(node)) {
        ident = local->ident;
        slotPointer = &local->slotIndex;
        if (local->type) {
            type = local->type->type;
            dims = local->type->dims;
        }
    } else {
        throw std::runtime_error("Invalid local var type");
    }

    int32_t slot = findLocalVar(localTable, ident, type);
    if (slot == -1) {
        slot = static_cast<int32_t>(localTable.size());
        localTable.emplace_back(ident, type, dims, isParam, isReturn);
    }
    if (slotPointer) *slotPointer = slot;
    return slot;
}

} // namespace semantic