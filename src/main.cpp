#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "lexer.h"
#include "tokenParser.h"
#include "ASTNodes/TopLevelNodes.h"
#include "analyzer.h"
#include "diagnostics.h"
#include "IR_translator.h"
#include "optimizer.h"
#include "jvm.h"

namespace {

std::string readFile(const std::string &path) {
    std::ifstream file(path);
    if (!file.is_open())
        throw std::runtime_error("File " + path + " does not exist");

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void writeFile(const std::string &path, const std::string &content) {
    std::filesystem::path filePath(path);
    if (filePath.has_parent_path() && !filePath.parent_path().empty())
        std::filesystem::create_directories(filePath.parent_path());

    std::ofstream file(path);
    if (!file.is_open())
        throw std::runtime_error("Cannot open file: " + path);
    file << content;
}

int32_t run(int argc, char *argv[]) {
    if (argc < 2)
        throw std::runtime_error("Bad argument line: expected file name");

    std::unordered_map<std::string, bool> flags = {
        { "-log",   false },
        { "-warn",  false },
        { "-opt",   false },
        { "-short", false }
    };

    std::string inputPath;
    std::filesystem::path outDir;

    for (int32_t argumentIndex = 1; argumentIndex < argc; argumentIndex++) {
        std::string argument = argv[argumentIndex];

        if (flags.count(argument)) {
            flags[argument] = true;
            continue;
        }

        const std::string pathPrefix = "-path=";
        if (argument.rfind(pathPrefix, 0) == 0) {
            std::string value = argument.substr(pathPrefix.size());
            if (value.empty())
                throw std::runtime_error("Bad argument line: -path= is empty");
            outDir = value;
            continue;
        }

        if (inputPath.empty())
            inputPath = argument;
        else
            throw std::runtime_error("Bad argument line: unknown flag \"" + argument + "\"");
    }

    if (inputPath.empty())
        throw std::runtime_error("Bad argument line: expected file name");

    diag::Diagnostics::instance().shortMode = flags.at("-short");
    diag::Diagnostics::instance().clear();

    std::filesystem::path sourcePath(inputPath);
    std::filesystem::path outPath = outDir.empty() ? sourcePath.parent_path() : outDir;
    if (outPath.empty()) outPath = ".";

    const std::filesystem::path logDir = "log";

    const std::string text = readFile(inputPath);
    std::vector<lexer::Token> tokens = lexer::tokenize(text, flags);

    parser::ASTContext context;
    parser::ModuleNode *module = parser::parseToAST(
        tokens, context, flags,
        flags.at("-log") ? logDir.string() + "/" : "");
    if (!module) {
        for (const std::string &message : diag::Diagnostics::instance().messages)
            std::cerr << message << "\n";
        return 1;
    }

    semantic::checkModule(module, flags, flags.at("-log") ? logDir.string() + "/" : "");

    if (!diag::Diagnostics::instance().empty()) {
        for (const std::string &message : diag::Diagnostics::instance().messages)
            std::cerr << message << "\n";
        return 1;
    }

    IR::Module irModule = IR::translateModule(module, flags);
    if (flags.at("-opt")) {
        for (IR::Function &function : irModule.functions)
            IR::optimizeFunction(function);
    }

    if (flags.at("-log")) {
        std::string dump;
        for (IR::Function &function : irModule.functions) {
            dump += "function " + function.ident
                    + " (params=" + std::to_string(function.countParams)
                    + ", locals=" + std::to_string(function.countLocalVars)
                    + ", temps=" + std::to_string(function.countTempVars) + ")\n";
            for (IR::Block &block : function.blocks)
                dump += "  block " + std::to_string(block.ID) + " ("
                        + std::to_string(block.Instructions.size()) + " instr)\n";
        }
        writeFile((logDir / "IR.txt").string(), dump);
    }

    codegen::generateJVMClass(irModule, sourcePath.stem().string(),
                              outPath.string(), flags);

    return 0;
}

} // namespace

int main(int argc, char *argv[]) {
    try {
        return run(argc, argv);
    } catch (const std::exception &exception) {
        std::cerr << exception.what() << "\n";
        return 1;
    }
}