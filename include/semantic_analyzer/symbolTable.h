#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include <string>
#include <vector>

#include "analyzer.h"

namespace semantic {

void initTable(std::vector<Symbol> &table);
int32_t findSymbol(const std::vector<Symbol> &table, const std::string &ident);
void addSymbol(parser::ASTNode *node, std::vector<Symbol> &table, const Symbol &symbol);

} // namespace semantic

#endif // SYMBOL_TABLE_H