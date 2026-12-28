#ifndef TOKEN_PARSER_H
#define TOKEN_PARSER_H

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "lexer.h"
#include "ASTNodes/ASTContext.h"
#include "ASTNodes/TopLevelNodes.h"

namespace parser {

ModuleNode *parseToAST(std::vector<lexer::Token> &tokens, ASTContext &context,
                       const std::unordered_map<std::string, bool> &flags,
                       std::string dumpPrefix = "");

} // namespace parser

#endif // TOKEN_PARSER_H