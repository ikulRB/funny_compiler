#ifndef ANALYZER_H
#define ANALYZER_H

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "lexer.h"
#include "ASTNodes/TopLevelNodes.h"

namespace semantic {

enum SymbolType {
    VAR,
    FUNCTION,
    FORMULA
};

struct Symbol {
    std::string ident;
    SymbolType symbolType;
    std::vector<parser::TypeNode::Type> valueTypes;
    std::vector<parser::TypeNode::Type> paramTypes;
    std::vector<uint32_t> valueDims;
    std::vector<uint32_t> paramDims;
    bool isInit;
    bool isParam;

    Symbol(std::string ident, SymbolType symbolType, parser::TypeNode::Type type,
           uint32_t dim, bool isParam)
           : ident(std::move(ident)), symbolType(symbolType),
             valueTypes{ type }, valueDims{ dim }, isInit(false), isParam(isParam) {}

    Symbol(std::string ident, SymbolType symbolType,
           std::vector<parser::TypeNode::Type> types)
           : ident(std::move(ident)), symbolType(symbolType),
             valueTypes(std::move(types)), isInit(true), isParam(false) {}

    Symbol(std::string ident, SymbolType symbolType)
           : ident(std::move(ident)), symbolType(symbolType),
             isInit(true), isParam(false) {}
};

void checkModule(parser::ModuleNode *module,
                 const std::unordered_map<std::string, bool> &flags,
                 std::string dumpPrefix = "");

} // namespace semantic

#endif // ANALYZER_H