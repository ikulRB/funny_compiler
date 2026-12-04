#ifndef TOKEN_VECTOR_H
#define TOKEN_VECTOR_H

#include "lexer.h"

namespace parser {

lexer::Token &peek(std::vector<lexer::Token> &tokens, unsigned pos);
void advance(std::vector<lexer::Token> &tokens, unsigned &pos);
lexer::Token expect(std::vector<lexer::Token> &tokens, unsigned &pos, lexer::TokenType type, const std::string &value = "");
[[noreturn]] void error(std::vector<lexer::Token> &tokens, unsigned pos, const std::string &msg);

} // namespace parser

#endif //TOKEN_VECTOR_H