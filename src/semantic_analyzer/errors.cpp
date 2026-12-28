#include <cctype>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

#include "errors.h"
#include "diagnostics.h"

namespace semantic {

namespace {

const char *RESET_COLOR  = "\033[0m";
const char *RED_COLOR    = "\033[31m";
const char *YELLOW_COLOR = "\033[33m";

std::string upFirstChar(std::string_view functionName) {
    std::string result(functionName);
    if (!result.empty())
        result[0] = static_cast<char>(
            std::toupper(static_cast<unsigned char>(result[0]))
        );
    return result;
}

void error(std::string_view functionName, parser::ASTNode *node, std::string message,
           bool fatal = true, bool fatalWarning = false) {
    std::string body = upFirstChar(functionName) + ": " + std::to_string(node->line) + ":"
                       + std::to_string(node->column) + ". " + message;

    if (fatal) {
        std::string coloredMessage = std::string(RED_COLOR) + body + RESET_COLOR;
        if (diag::shortMode()) throw std::runtime_error(coloredMessage);
        diag::Diagnostics::instance().add(coloredMessage);
        throw diag::AbortNode{};
    }
    if (fatalWarning) {
        std::string coloredMessage = std::string(YELLOW_COLOR) + body + RESET_COLOR;
        if (diag::shortMode()) throw std::runtime_error(coloredMessage);
        diag::Diagnostics::instance().add(coloredMessage);
        return;
    }
    std::cout << YELLOW_COLOR << body << RESET_COLOR << std::endl;
}

} // namespace

void undefinedSymbolError(parser::ASTNode *node) {
    error(__func__, node, "Symbol does not exist in this scope");
}

void redefinitionError(parser::ASTNode *node) {
    error(__func__, node, "Symbol already exists");
}

void unknownTypeError(parser::ASTNode *node) {
    error(__func__, node, "Unknown type");
}

void badAssignSignatureError(parser::AssignNode *node) {
    error(__func__, node, "Different counts of targets and values");
}

void notCollableSymbolError(parser::CallNode *node) {
    error(__func__, node, "\"" + node->ident + "\" is not function");
}

void callSignatureError(parser::CallNode *node) {
    error(__func__, node, "Function \"" + node->ident + "\" has other signature");
}

void notReferenceableSymbolError(parser::FormulaRefNode *node) {
    error(__func__, node, "\"" + node->ident + "\" is not formula");
}

void formulaRefInConditionError(parser::BoolExprNode *node) {
    error(__func__, node, "Formula reference can not be in condition");
}

void formulaSignatureError(parser::FormulaRefNode *node) {
    error(__func__, node, "Formula \"" + node->ident + "\" has other signature");
}

void invalidValueTypeError(parser::AssignNode *node) {
    error(__func__, node, "Value type mismatch");
}

void nonAssignableTypeError(parser::AssignableNode *node) {
    error(__func__, node, "This type is not assignable");
}

void accessNotArrayError(parser::ArrayAccessNode *node) {
    error(__func__, node, "Operator [] can be applied only to array");
}

void arrayIndexTypeError(parser::ArrayAccessNode *node) {
    error(__func__, node, "Array index must be int");
}

void comparisonOperandsTypesError(parser::ComparisonNode *node) {
    error(__func__, node, "Operator == can be only between equal types");
}

void binOpSignatureError(parser::BinOpNode *node) {
    error(__func__, node,
          std::string("Operator \"") + node->op + "\" can be only between int and int");
}

void unaryOpSignatureError(parser::UnaryOpNode *node) {
    error(__func__, node,
          std::string("Operator \"") + node->op + "\" can be only before int");
}

void callReturnsSignatureError(parser::CallNode *node) {
    error(__func__, node,
          "In expression function \"" + node->ident + "\" must returns one value");
}

void paramModificationError(parser::AssignableNode *node) {
    error(__func__, node,
          "Cannot modify function parameter \"" + node->ident + "\"");
}

void uninitializedReturnWarning(parser::ParamNode *node,
                                const std::unordered_map<std::string, bool> &flags) {
    error(__func__, node,
          "Return variable \"" + node->ident + "\" is not initialized",
          false, flags.at("-warn"));
}

} // namespace semantic