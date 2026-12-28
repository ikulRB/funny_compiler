#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include "tokenVector.h"
#include "diagnostics.h"

namespace parser {

namespace {

const char *RESET_COLOR = "\033[0m";
const char *RED_COLOR   = "\033[31m";

[[noreturn]] void parseError(const std::string &message, const lexer::Token &token) {
    std::string coloredMessage = std::string(RED_COLOR) + "SyntaxError: " + message +
                                 " at " + std::to_string(token.line) + ":" +
                                 std::to_string(token.column) + RESET_COLOR;
    if (diag::shortMode()) throw std::runtime_error(coloredMessage);
    diag::Diagnostics::instance().add(coloredMessage);
    throw diag::AbortParse{};
}

} // namespace

lexer::Token &peek(std::vector<lexer::Token> &tokens, size_t position) {
    return tokens[position];
}

void advance(std::vector<lexer::Token> &tokens, size_t &position) {
    if (position < tokens.size() - 1) position++;
}

lexer::Token expect(std::vector<lexer::Token> &tokens, size_t &position,
                    lexer::TokenType type, const std::string &value) {
    lexer::Token &token = tokens[position];
    if (token.type != type) {
        parseError("expected " + (value.empty() ? "another token" : "\"" + value + "\""), token);
    }
    lexer::Token copy = token;
    position++;
    return copy;
}

void error(std::vector<lexer::Token> &tokens, size_t position, const std::string &message) {
    parseError(message, tokens[position]);
}

} // namespace parser