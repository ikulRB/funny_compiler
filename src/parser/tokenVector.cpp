#include <stdexcept>
#include "tokenVector.h"

namespace parser {

lexer::Token &peek(std::vector<lexer::Token> &tokens, unsigned pos) {
    return tokens[pos];
}

void advance(std::vector<lexer::Token> &tokens, unsigned &pos) {
    if (pos < tokens.size() - 1) pos++;
}

lexer::Token expect(std::vector<lexer::Token> &tokens, unsigned &pos, lexer::TokenType type, const std::string &value) {
    lexer::Token &t = tokens[pos];
    if (t.type != type) {
        throw std::runtime_error(
            "expected " + (value.empty() ? "another token" : "\"" + value + "\"") +
            " at " + std::to_string(t.line) + ":" + std::to_string(t.column)
        );
    }
    lexer::Token copy = t;
    pos++;
    return copy;
}

void error(std::vector<lexer::Token> &tokens, unsigned pos, const std::string &msg) {
    lexer::Token &t = tokens[pos];
    throw std::runtime_error(
        msg + " at " + std::to_string(t.line) + ":" + std::to_string(t.column)
    );
}

} // namespace parser