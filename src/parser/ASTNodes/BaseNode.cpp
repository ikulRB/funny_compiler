#include "ASTNodes/BaseNode.h"

namespace parser {

nlohmann::json ASTNode::dump() const {
    return *this;
}

void init(lexer::Token token, ASTNode &node) {
    node.line = token.line;
    node.column = token.column;
}

} // namespace parser