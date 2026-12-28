#ifndef BASE_NODE_H
#define BASE_NODE_H

#include <cstdint>
#include <nlohmann/json.hpp>

#include "ASTContext.h"
#include "lexer.h"
#include "tokenVector.h"

using json = nlohmann::json;

namespace parser {

template <typename T>
auto to_json(nlohmann::json &jsonValue, const T *pointer) -> decltype(pointer->dump(), void()) {
    if (pointer) jsonValue = pointer->dump();
    else jsonValue = nullptr;
}

#define SERIALIZE(Parent, Type, ...) \
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Type, __VA_ARGS__) \
    nlohmann::json dump() const override { \
        nlohmann::json jsonValue = Parent::dump(); \
        jsonValue.update(*this); \
        jsonValue["$type"] = #Type; \
        return jsonValue; \
    }

#define SERIALIZE_EMPTY(Parent, Type) \
    nlohmann::json dump() const override { \
        nlohmann::json jsonValue = Parent::dump(); \
        jsonValue["$type"] = #Type; \
        return jsonValue; \
    }

struct ASTNode {
    uint32_t line;
    uint32_t column;

    virtual ~ASTNode() = default;

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(ASTNode, line, column)
    virtual nlohmann::json dump() const;
};

void init(lexer::Token token, ASTNode &node);

} // namespace parser

#endif // BASE_NODE_H