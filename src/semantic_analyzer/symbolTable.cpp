#include <cstdint>
#include <string>
#include <vector>

#include "errors.h"
#include "symbolTable.h"

namespace semantic {

void initTable(std::vector<Symbol> &table) {
    Symbol symbol("length", SymbolType::FUNCTION, {parser::TypeNode::Type::INTEGER});
    symbol.paramTypes.push_back(parser::TypeNode::Type::ARRAY_INTEGER);
    symbol.paramDims.push_back(1);
    table.push_back(symbol);
}

int32_t findSymbol(const std::vector<Symbol> &table, const std::string &ident) {
    size_t size = table.size();
    for (size_t index = 0; index < size; index++)
        if (table[index].ident == ident) return static_cast<int32_t>(index);

    return -1;
}

void addSymbol(parser::ASTNode *node, std::vector<Symbol> &table, const Symbol &symbol) {
    if (findSymbol(table, symbol.ident) == -1)
        table.push_back(symbol);
    else redefinitionError(node);
}

} // namespace semantic