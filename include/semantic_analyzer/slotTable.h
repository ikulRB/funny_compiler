#ifndef SLOT_TABLE_H
#define SLOT_TABLE_H

#include <cstdint>
#include <string>
#include <vector>

#include "TopLevelNodes.h"

namespace semantic {

int32_t findLocalVar(const std::vector<parser::LocalVar> &localTable,
                     const std::string &ident, parser::TypeNode::Type type);
int32_t addLocalVar(std::vector<parser::LocalVar> &localTable, parser::ASTNode *node,
                    bool isParam, bool isReturn);

} // namespace semantic

#endif // SLOT_TABLE_H