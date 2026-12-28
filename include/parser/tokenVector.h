#ifndef TOKEN_VECTOR_H
#define TOKEN_VECTOR_H

#include <cstdint>
#include <vector>
#include "lexer.h"

namespace parser {

lexer::Token &peek(std::vector<lexer::Token> &tokens, size_t position);
void advance(std::vector<lexer::Token> &tokens, size_t &position);
lexer::Token expect(std::vector<lexer::Token> &tokens, size_t &position,
                    lexer::TokenType type, const std::string &value = "");
[[noreturn]] void error(std::vector<lexer::Token> &tokens, size_t position,
                        const std::string &message);

} // namespace parser

#endif // TOKEN_VECTOR_H