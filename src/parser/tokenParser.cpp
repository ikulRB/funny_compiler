#include <cstddef>
#include <iostream>
#include <cctype>
#include <stdexcept>

#include "tokenParser.h"
#include "dumper.h"
#include "diagnostics.h"

namespace parser {

ModuleNode *parseToAST(std::vector<lexer::Token> &tokens, ASTContext &context,
                       const std::unordered_map<std::string, bool> &flags,
                       std::string dumpPrefix) {
    size_t position = 0;
    if (tokens.size() == 1) {
        if (diag::shortMode()) throw std::runtime_error("Module is empty");
        diag::Diagnostics::instance().add(
            std::string("\033[31m") + "SyntaxError: module is empty" + "\033[0m");
        return nullptr;
    }

    ModuleNode *module = nullptr;
    try {
        module = context.make<ModuleNode>(tokens, position, context);
    } catch (diag::AbortParse &) {
        return nullptr;
    }

    if (flags.at("-log")) saveASTDump(module, "AST", dumpPrefix);
    return module;
}

} // namespace parser