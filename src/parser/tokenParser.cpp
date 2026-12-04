#include <iostream>
#include <cctype>
#include <stdexcept>

#include "tokenParser.h"

namespace parser {

ModuleNode *parseToAST(std::vector<lexer::Token> &tokens, ASTContext &ctx) {
    unsigned pos = 0;
    ModuleNode *module = ctx.make<ModuleNode>(tokens, pos, ctx);
    return module;
}

} // namespace parser