#ifndef BASE_NODE_H
#define BASE_NODE_H

#include <nlohmann/json.hpp>

#include "ASTContext.h"
#include "lexer.h"
#include "tokenVector.h"

using json = nlohmann::json;

namespace parser {

template <typename T>
auto to_json(nlohmann::json &j, const T *ptr) -> decltype(ptr->dump(), void()) {
    if (ptr) j = ptr->dump();
    else j = nullptr;
}

#define SERIALIZE(Parent, Type, ...) \
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Type, __VA_ARGS__) \
    nlohmann::json dump() const override { \
        nlohmann::json j = Parent::dump(); \
        j.update(*this); \
        j["$type"] = #Type; \
        return j; \
    }

#define SERIALIZE_EMPTY(Parent, Type) \
    nlohmann::json dump() const override { \
        nlohmann::json j = Parent::dump(); \
        j["$type"] = #Type; \
        return j; \
    }

struct ASTNode {
    unsigned line, column;

    virtual ~ASTNode() = default;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(ASTNode, line, column)
    virtual nlohmann::json dump() const;
};

void init(lexer::Token token, ASTNode &node);

} // namespace parser

#endif  // BASE_NODE_H