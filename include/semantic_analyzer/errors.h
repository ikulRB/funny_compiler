#ifndef ERRORS_H
#define ERRORS_H

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "ASTNodes/TopLevelNodes.h"

namespace semantic {

void undefinedSymbolError(parser::ASTNode *node);
void redefinitionError(parser::ASTNode *node);
void unknownTypeError(parser::ASTNode *node);
void badAssignSignatureError(parser::AssignNode *node);
void notCollableSymbolError(parser::CallNode *node);
void callSignatureError(parser::CallNode *node);
void notReferenceableSymbolError(parser::FormulaRefNode *node);
void formulaRefInConditionError(parser::BoolExprNode *node);
void formulaSignatureError(parser::FormulaRefNode *node);
void invalidValueTypeError(parser::AssignNode *node);
void nonAssignableTypeError(parser::AssignableNode *node);
void accessNotArrayError(parser::ArrayAccessNode *node);
void arrayIndexTypeError(parser::ArrayAccessNode *node);
void comparisonOperandsTypesError(parser::ComparisonNode *node);
void binOpSignatureError(parser::BinOpNode *node);
void unaryOpSignatureError(parser::UnaryOpNode *node);
void callReturnsSignatureError(parser::CallNode *node);
void paramModificationError(parser::AssignableNode *node);

void uninitializedReturnWarning(parser::ParamNode *node,
                                const std::unordered_map<std::string, bool> &flags);

} // namespace semantic

#endif // ERRORS_H