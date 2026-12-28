#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <stdexcept>
#include "lexer.h"
#include "diagnostics.h"

namespace lexer {

namespace {

const char *RESET_COLOR = "\033[0m";
const char *RED_COLOR   = "\033[31m";

void reportLexError(const std::string &message, uint32_t line, uint32_t column) {
    std::string coloredMessage = std::string(RED_COLOR) + "SyntaxError: " + message +
                                 " at " + std::to_string(line) + ":" +
                                 std::to_string(column) + RESET_COLOR;
    if (diag::shortMode()) throw std::runtime_error(coloredMessage);
    diag::Diagnostics::instance().add(coloredMessage);
}

bool isDigit(char character) {
    return character >= '0' && character <= '9';
}

bool isAlpha(char character) {
    return (character >= 'a' && character <= 'z') ||
           (character >= 'A' && character <= 'Z') ||
           character == '_';
}

bool isSpace(char character) {
    return character == ' ' || character == '\t' ||
           character == '\r' || character == '\n';
}

} // namespace

void initTokensMap() {
    if (tokensMap.empty()) {
        for (uint32_t index = 0; index < EOF_TOKEN; index++) {
            if (index == IDENT || index == NUMBER) continue;
            tokensMap[TokenTypeNames[index]] = static_cast<TokenType>(index);
        }
    }
}

DFAState transition(DFAState state, char character) {
    switch (state) {
        case S_START:
            if (isAlpha(character)) return S_IDENT;
            if (isDigit(character)) return S_NUMBER;
            if (character == '/')   return S_SLASH;
            if (character == '=')   return S_EQ;
            if (character == '!')   return S_NEQ;
            if (character == '<')   return S_LT;
            if (character == '>')   return S_GT;
            if (character == '-')   return S_MINUS;
            return S_TRAP;

        case S_IDENT:
            if (isAlpha(character) || isDigit(character)) return S_IDENT;
            return S_TRAP;

        case S_NUMBER:
            if (isDigit(character)) return S_NUMBER;
            return S_TRAP;

        case S_SLASH:
            if (character == '/') return S_COMMENT;
            return S_TRAP;

        case S_COMMENT:
            if (character == '\n') return S_TRAP;
            return S_COMMENT;

        case S_EQ:
            if (character == '=') return S_TRAP;
            if (character == '>') return S_TRAP;
            return S_TRAP;

        case S_NEQ:
            if (character == '=') return S_TRAP;
            return S_TRAP;

        case S_LT:
            if (character == '=') return S_TRAP;
            return S_TRAP;

        case S_GT:
            if (character == '=') return S_TRAP;
            return S_TRAP;

        case S_MINUS:
            if (character == '>') return S_TRAP;
            return S_TRAP;

        default:
            return S_TRAP;
    }
}

std::vector<Token> tokenize(const std::string &text,
                            const std::unordered_map<std::string, bool> &flags) {
    (void)flags;
    initTokensMap();

    std::vector<Token> tokens;
    size_t index = 0;
    size_t length = text.length();

    uint32_t currentLine = 1;
    uint32_t currentColumn = 1;

    while (index < length) {
        char startCharacter = text[index];

        if (isSpace(startCharacter)) {
            if (startCharacter == '\n') {
                currentLine++;
                currentColumn = 1;
            } else {
                currentColumn++;
            }
            index++;
            continue;
        }

        DFAState state = S_START;
        size_t startIndex = index;
        uint32_t startLine = currentLine;
        uint32_t startColumn = currentColumn;
        bool isComment = false;
        bool isSingleCharacter = false;

        std::string singleString(1, startCharacter);
        if (tokensMap.find(singleString) != tokensMap.end() &&
            startCharacter != '/' && startCharacter != '=' && startCharacter != '!' &&
            startCharacter != '<' && startCharacter != '>' && startCharacter != '-') {
            isSingleCharacter = true;
            index++;
            currentColumn++;
        } else {
            while (index < length) {
                char character = text[index];
                DFAState nextState = transition(state, character);

                if (nextState == S_COMMENT) {
                    while (index < length && text[index] != '\n') {
                        index++;
                    }
                    isComment = true;
                    break;
                }

                if (nextState == S_TRAP) {
                    if ((state == S_EQ && (character == '=' || character == '>')) ||
                        (state == S_NEQ && character == '=') ||
                        (state == S_LT && character == '=') ||
                        (state == S_GT && character == '=') ||
                        (state == S_MINUS && character == '>')) {
                        index++;
                        currentColumn++;
                    }
                    break;
                }

                state = nextState;
                index++;
                currentColumn++;
            }
        }

        if (isComment) {
            continue;
        }

        if (index == startIndex) {
            reportLexError("unexpected character '" + std::string(1, startCharacter) + "'",
                           startLine, startColumn);
            index++;
            currentColumn++;
            continue;
        }

        std::string lexeme = text.substr(startIndex, index - startIndex);
        Token token;
        token.line = startLine;
        token.column = startColumn;

        if (isSingleCharacter) {
            token.type = tokensMap[lexeme];
            token.value = lexeme;
        } else if (state == S_IDENT) {
            token.type = IDENT;
            auto iterator = tokensMap.find(lexeme);
            if (iterator != tokensMap.end()) token.type = iterator->second;
            token.value = lexeme;
        } else if (state == S_NUMBER) {
            token.type = NUMBER;
            token.value = lexeme;
        } else {
            auto iterator = tokensMap.find(lexeme);
            if (iterator != tokensMap.end()) {
                token.type = iterator->second;
                token.value = lexeme;
            } else {
                reportLexError("unknown token \"" + lexeme + "\"", startLine, startColumn);
                continue;
            }
        }

        tokens.push_back(token);
    }

    Token eofToken;
    eofToken.type = EOF_TOKEN;
    eofToken.value = "EOF";
    eofToken.line = currentLine;
    eofToken.column = currentColumn;
    tokens.push_back(eofToken);

    return tokens;
}

} // namespace lexer