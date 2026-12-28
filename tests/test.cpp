#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include <nlohmann/json.hpp>

#include "TestFramework.h"
#include "../include/lexer/lexer.h"
#include "../include/parser/tokenParser.h"
#include "../include/semantic_analyzer/analyzer.h"
#include "../include/semantic_analyzer/diagnostics.h"

using json = nlohmann::json;

void runTest(const std::string &name, const std::string &parsExpect, const std::string &semExpect,
             const std::string &source, int testNumber, TestRunner &t) {
    bool parsePassed = false;
    std::string parseStatus = "ERR";
    std::string semStatus = "ERR";
    std::string errorMsg = "";

    std::unordered_map<std::string, bool> flags = {
        { "-log", true },
        { "-warn", true },
        { "-opt", false },
        { "-short", true }
    };

    diag::Diagnostics::instance().shortMode = true;
    diag::Diagnostics::instance().clear();

    std::string numStr = (testNumber < 10 ? "0" : "") + std::to_string(testNumber);

    try {
        std::vector<lexer::Token> tokens = lexer::tokenize(source, flags);
        parser::ASTContext ctx;
        parser::ModuleNode *mod = parser::parseToAST(tokens, ctx, flags, "tests/gen/test_" + numStr + "/");
        if (!mod) throw std::runtime_error("AST is empty");

        parsePassed = true;
        parseStatus = "OK";

        semantic::checkModule(mod, flags, "tests/gen/test_" + numStr + "/");
        semStatus = "OK";
    }
    catch (const std::exception &e) {
        errorMsg = e.what();
        if (!parsePassed) {
            parseStatus = "ERR";
            semStatus = "ERR";
        }
        else semStatus = "ERR";
    }
    catch (const diag::AbortParse &) {
        parseStatus = "ERR";
        semStatus = "ERR";
    }
    catch (const diag::AbortNode &) {
        semStatus = "ERR";
    }

    bool overallPassed = (parseStatus == parsExpect) && (semStatus == semExpect);
    
    std::string statusColor = overallPassed ? Color::GREEN : Color::RED;
    std::string statusText = overallPassed ? "[ OK ]" : "[FAIL]";

    std::cout << statusColor << statusText << Color::RESET << " ";

    std::string paddedName = name;
    if (paddedName.length() > 25) {
        paddedName = paddedName.substr(0, 22) + "...";
    } else {
        paddedName.append(25 - paddedName.length(), ' ');
    }
    std::cout << paddedName << "   ";

    auto formatCheck = [&](const std::string &label, const std::string &actual, const std::string &expected) {
        std::string color = (actual == expected) ? Color::GREEN : Color::RED;
        std::string actPadded = (actual == "OK") ? "OK " : "ERR";
        std::string expPadded = (expected == "OK") ? "OK " : "ERR";

        std::cout << label << ": " << color << actPadded << " | " << expPadded << Color::RESET;
    };

    formatCheck("pars", parseStatus, parsExpect);
    std::cout << "   ";
    formatCheck("sem", semStatus, semExpect);

    if (!overallPassed && !errorMsg.empty()) {
        std::cout << "  " << Color::YELLOW << "[" << errorMsg << "]" << Color::RESET;
    }
    std::cout << "\n";

    t.addResult(overallPassed);
}

int main() {
    TestRunner t;
    t.printHeader();
    
    std::ifstream file("tests/cases.json");
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open tests/cases.json\n";
        return 1;
    }
    
    json cases;
    file >> cases;

    int testNumber = 0;
    for (const auto &tc : cases) {
        testNumber++;
        std::string name = tc.value("name", "unnamed");
        std::string parsExpect = tc.contains("pars_expect") ? tc["pars_expect"].get<std::string>() : tc.value("expect", "OK");
        std::string semExpect  = tc.contains("sem_expect")  ? tc["sem_expect"].get<std::string>()  : tc.value("expect", "OK");
        std::string source = tc.value("source", "");

        runTest(name, parsExpect, semExpect, source, testNumber, t);
    }

    return t.summary();
}