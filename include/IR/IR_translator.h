#ifndef IR_TRANSLATOR_H
#define IR_TRANSLATOR_H

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "TopLevelNodes.h"

namespace IR {

using Operand = int32_t;

inline Operand operandLocal(int32_t index)      { return index; }
inline Operand operandConstant(int32_t value)   { return -(value + 1); }
inline bool    operandIsConstant(Operand operand) { return operand < 0; }
inline int32_t operandConstValue(Operand operand) { return -operand - 1; }

struct Instruction { virtual ~Instruction() = default; };

struct AssignInstruction : Instruction {
    enum Op { ADD, SUB, MUL, DIV, COPY, NEG };
    Operand target;
    Operand left;
    Op      op;
    Operand right;

    AssignInstruction(Operand target, Operand left, Op op, Operand right)
        : target(target), left(left), op(op), right(right) {}
};

struct ArrayGetInstruction : Instruction {
    Operand target;
    Operand array;
    Operand index;

    ArrayGetInstruction(Operand target, Operand array, Operand index)
        : target(target), array(array), index(index) {}
};

struct ArraySetInstruction : Instruction {
    Operand target;
    Operand array;
    Operand index;
    Operand value;

    ArraySetInstruction(Operand target, Operand array, Operand index, Operand value)
        : target(target), array(array), index(index), value(value) {}
};

struct LengthInstruction : Instruction {
    Operand target;
    Operand array;

    LengthInstruction(Operand target, Operand array) : target(target), array(array) {}
};

struct ArrayCopyInstruction : Instruction {
    Operand target;
    Operand array;

    ArrayCopyInstruction(Operand target, Operand array) : target(target), array(array) {}
};

struct CallInstruction : Instruction {
    std::vector<Operand> targets;
    std::string          ident;
    std::vector<Operand> arguments;

    CallInstruction(std::vector<Operand> targets, std::string ident,
                    std::vector<Operand> arguments)
        : targets(std::move(targets)), ident(std::move(ident)),
          arguments(std::move(arguments)) {}
};

struct GoToInstruction : Instruction {
    uint32_t blockId;
    explicit GoToInstruction(uint32_t blockId) : blockId(blockId) {}
};

struct IfValueInstruction : Instruction {
    uint32_t gotoId;
    Operand  condition;

    IfValueInstruction(uint32_t gotoId, Operand condition)
        : gotoId(gotoId), condition(condition) {}
};

struct IfCmpInstruction : Instruction {
    enum Op { EQ, NEQ, LT, LE, GT, GE };
    uint32_t gotoId;
    Operand  left;
    Op       op;
    Operand  right;

    IfCmpInstruction(uint32_t gotoId, Operand left, Op op, Operand right)
        : gotoId(gotoId), left(left), op(op), right(right) {}
};

struct ReturnInstruction : Instruction {
    std::vector<Operand> values;
    explicit ReturnInstruction(std::vector<Operand> values) : values(std::move(values)) {}
};

struct Block {
    uint32_t ID;
    std::vector<std::unique_ptr<Instruction>> Instructions;

    explicit Block(uint32_t ID) : ID(ID) {}
    Block(Block &&) = default;
    Block &operator=(Block &&) = default;
    Block(const Block &) = delete;
    Block &operator=(const Block &) = delete;
};

struct Function {
    std::string ident;
    uint32_t countParams = 0;
    uint32_t countLocalVars = 0;
    uint32_t countTempVars = 0;
    std::vector<Block> blocks;

    std::vector<parser::TypeNode::Type> paramTypes;
    std::vector<uint32_t>               paramDims;
    std::vector<parser::TypeNode::Type> slotTypes;
    std::vector<uint32_t>               slotDims;
    std::vector<parser::TypeNode::Type> returnTypes;
    std::vector<uint32_t>               returnDims;

    Function() = default;
    Function(Function &&) = default;
    Function &operator=(Function &&) = default;
    Function(const Function &) = delete;
    Function &operator=(const Function &) = delete;
};

struct Module { std::vector<Function> functions; };

Module translateModule(parser::ModuleNode *module,
                       const std::unordered_map<std::string, bool> &flags);

} // namespace IR

#endif