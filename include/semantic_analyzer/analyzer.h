#ifndef ANALYZER_H
#define ANALYZER_H

#include <string>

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
    bool isInit;
    bool isParam;

    // vars
    Symbol(std::string ident, SymbolType symbolType, parser::TypeNode::Type type, bool isParam)
           : ident(std::move(ident)), symbolType(symbolType), 
             valueTypes{ type }, isInit(false), isParam(isParam) {}

    // funcs
    Symbol(std::string ident, SymbolType symbolType, std::vector<parser::TypeNode::Type> types)
           : ident(std::move(ident)), symbolType(symbolType), 
             valueTypes(std::move(types)), isInit(true), isParam(false) {}

    // formulas
    Symbol(std::string ident, SymbolType symbolType)
           : ident(std::move(ident)), symbolType(symbolType), 
             isInit(true), isParam(false) {}
};

void checkModule(parser::ModuleNode *module);

} // namespace semantic

#endif  // ANALYZER_H"