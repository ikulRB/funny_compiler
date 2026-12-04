#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <stdexcept>

#include "lexer.h"
#include "tokenParser.h"
#include "ASTNodes/TopLevelNodes.h"

std::string readFile(const std::string &path) {
    std::ifstream file(path);
    if (!file.is_open())
        throw std::runtime_error("File " + path + " does not exist");

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void writeFile(const std::string &path, const std::string &content) {
    std::ofstream file(path);
    if (!file.is_open())
        throw std::runtime_error("Cannot open file: " + path);

    file << content;
}


int main(int argc, char *argv[]) {
    if (argc < 2)
        throw std::runtime_error("Bad argument line: expected file name");

    const std::string text = readFile(argv[1]);
    std::vector<lexer::Token> tokens = lexer::tokenize(text);

    parser::ASTContext ctx;
    parser::ModuleNode *AST = parser::parseToAST(tokens, ctx);
    if (!AST) throw std::runtime_error("AST is empty");
    writeFile("AST_dump.json", AST->dump().dump(4));
    
    return 0;
}
