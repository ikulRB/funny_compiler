#ifndef TOKEN_PARSER_H
#define TOKEN_PARSER_H

#include "lexer.h"
#include "ASTNodes/ASTContext.h"
#include "ASTNodes/TopLevelNodes.h"

namespace parser {

ModuleNode *parseToAST(std::vector<lexer::Token> &tokens, ASTContext &ctx);

} //namespace parser

#endif //TOKEN_PARSER_H