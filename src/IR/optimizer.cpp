#include <algorithm>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "optimizer.h"

namespace IR {

namespace {

bool isConst(Operand operand) {
    return operand < 0;
}

int32_t constValue(Operand operand) {
    return -operand - 1;
}

Operand makeConst(int32_t value) {
    return -(value + 1);
}

void simplifyConstants(Block &block) {
    std::unordered_map<Operand, int32_t> known;

    for (auto &instructionPointer : block.Instructions) {
        auto *assignInstruction = dynamic_cast<AssignInstruction*>(instructionPointer.get());
        if (!assignInstruction) continue;

        auto get = [&](Operand operand) -> Operand {
            if (isConst(operand)) return operand;
            auto iterator = known.find(operand);
            return iterator != known.end() ? makeConst(iterator->second) : operand;
        };

        assignInstruction->left  = get(assignInstruction->left);
        assignInstruction->right = get(assignInstruction->right);

        if (isConst(assignInstruction->left) && isConst(assignInstruction->right)) {
            int32_t leftValue = constValue(assignInstruction->left);
            int32_t rightValue = constValue(assignInstruction->right);
            int32_t result = 0;
            bool folded = true;

            switch (assignInstruction->op) {
                case AssignInstruction::ADD: result = leftValue + rightValue; break;
                case AssignInstruction::SUB: result = leftValue - rightValue; break;
                case AssignInstruction::MUL: result = leftValue * rightValue; break;
                case AssignInstruction::DIV:
                    if (rightValue == 0) { folded = false; break; }
                    result = leftValue / rightValue;
                    break;
                case AssignInstruction::COPY: result = leftValue; break;
                case AssignInstruction::NEG: result = -leftValue; break;
            }
            if (folded) {
                assignInstruction->left  = makeConst(result);
                assignInstruction->op    = AssignInstruction::COPY;
                assignInstruction->right = makeConst(0);
                known[assignInstruction->target] = result;
                continue;
            }
        }

        if (assignInstruction->op == AssignInstruction::ADD &&
            isConst(assignInstruction->right) && constValue(assignInstruction->right) == 0) {
            assignInstruction->op = AssignInstruction::COPY;
            assignInstruction->right = makeConst(0);
        } else if (assignInstruction->op == AssignInstruction::ADD &&
                   isConst(assignInstruction->left) && constValue(assignInstruction->left) == 0) {
            assignInstruction->left = assignInstruction->right;
            assignInstruction->op = AssignInstruction::COPY;
            assignInstruction->right = makeConst(0);
        } else if (assignInstruction->op == AssignInstruction::SUB &&
                   isConst(assignInstruction->right) && constValue(assignInstruction->right) == 0) {
            assignInstruction->op = AssignInstruction::COPY;
            assignInstruction->right = makeConst(0);
        } else if (assignInstruction->op == AssignInstruction::MUL &&
                   isConst(assignInstruction->right) && constValue(assignInstruction->right) == 1) {
            assignInstruction->op = AssignInstruction::COPY;
            assignInstruction->right = makeConst(0);
        } else if (assignInstruction->op == AssignInstruction::MUL &&
                   isConst(assignInstruction->left) && constValue(assignInstruction->left) == 1) {
            assignInstruction->left = assignInstruction->right;
            assignInstruction->op = AssignInstruction::COPY;
            assignInstruction->right = makeConst(0);
        } else if (assignInstruction->op == AssignInstruction::MUL &&
                   isConst(assignInstruction->right) && constValue(assignInstruction->right) == 0) {
            assignInstruction->left = makeConst(0);
            assignInstruction->op = AssignInstruction::COPY;
            assignInstruction->right = makeConst(0);
        } else if (assignInstruction->op == AssignInstruction::DIV &&
                   isConst(assignInstruction->right) && constValue(assignInstruction->right) == 1) {
            assignInstruction->op = AssignInstruction::COPY;
            assignInstruction->right = makeConst(0);
        }

        if (assignInstruction->op == AssignInstruction::COPY &&
            isConst(assignInstruction->left))
            known[assignInstruction->target] = constValue(assignInstruction->left);
        else
            known.erase(assignInstruction->target);
    }
}

struct CSEKey {
    AssignInstruction::Op op;
    Operand left;
    Operand right;

    bool operator==(const CSEKey &other) const {
        return op == other.op && left == other.left && right == other.right;
    }
};

struct CSEKeyHash {
    size_t operator()(const CSEKey &key) const {
        size_t result = std::hash<int32_t>{}(static_cast<int32_t>(key.op));
        result ^= std::hash<int32_t>{}(key.left) + 0x9e3779b9 + (result << 6) + (result >> 2);
        result ^= std::hash<int32_t>{}(key.right) + 0x9e3779b9 + (result << 6) + (result >> 2);
        return result;
    }
};

void localCSE(Block &block) {
    std::unordered_map<CSEKey, Operand, CSEKeyHash> seen;
    std::unordered_map<Operand, Operand> replacement;

    auto resolve = [&](Operand operand) {
        while (replacement.count(operand)) operand = replacement[operand];
        return operand;
    };

    for (auto &instructionPointer : block.Instructions) {
        auto *assignInstruction = dynamic_cast<AssignInstruction*>(instructionPointer.get());
        if (!assignInstruction) continue;

        assignInstruction->left  = resolve(assignInstruction->left);
        assignInstruction->right = resolve(assignInstruction->right);

        if (assignInstruction->op == AssignInstruction::COPY ||
            assignInstruction->op == AssignInstruction::NEG) {
            seen.clear();
            continue;
        }

        CSEKey key{ assignInstruction->op, assignInstruction->left, assignInstruction->right };
        auto iterator = seen.find(key);
        if (iterator != seen.end()) {
            replacement[assignInstruction->target] = iterator->second;
            assignInstruction->left  = iterator->second;
            assignInstruction->op    = AssignInstruction::COPY;
            assignInstruction->right = makeConst(0);
        } else {
            seen[key] = assignInstruction->target;
        }
    }

    if (!replacement.empty()) {
        for (auto &instructionPointer : block.Instructions) {
            if (auto *assignInstruction = dynamic_cast<AssignInstruction*>(instructionPointer.get())) {
                assignInstruction->left  = resolve(assignInstruction->left);
                assignInstruction->right = resolve(assignInstruction->right);
            } else if (auto *cmpInstruction = dynamic_cast<IfCmpInstruction*>(instructionPointer.get())) {
                cmpInstruction->left  = resolve(cmpInstruction->left);
                cmpInstruction->right = resolve(cmpInstruction->right);
            } else if (auto *getInstruction = dynamic_cast<ArrayGetInstruction*>(instructionPointer.get())) {
                getInstruction->array = resolve(getInstruction->array);
                getInstruction->index = resolve(getInstruction->index);
            } else if (auto *setInstruction = dynamic_cast<ArraySetInstruction*>(instructionPointer.get())) {
                setInstruction->array = resolve(setInstruction->array);
                setInstruction->index = resolve(setInstruction->index);
                setInstruction->value = resolve(setInstruction->value);
            } else if (auto *returnInstruction = dynamic_cast<ReturnInstruction*>(instructionPointer.get())) {
                for (Operand &value : returnInstruction->values) value = resolve(value);
            }
        }
    }
}

bool isSideEffect(Instruction *instruction) {
    if (dynamic_cast<CallInstruction*>(instruction)) return true;
    if (dynamic_cast<ArraySetInstruction*>(instruction)) return true;
    if (dynamic_cast<ArrayCopyInstruction*>(instruction)) return true;
    if (dynamic_cast<ReturnInstruction*>(instruction)) return true;
    if (dynamic_cast<GoToInstruction*>(instruction)) return true;
    if (dynamic_cast<IfCmpInstruction*>(instruction)) return true;
    if (dynamic_cast<IfValueInstruction*>(instruction)) return true;
    return false;
}

void collectUses(Instruction *instruction, std::unordered_set<Operand> &uses) {
    auto addUse = [&](Operand operand) {
        if (operand >= 0) uses.insert(operand);
    };

    if (auto *assignInstruction = dynamic_cast<AssignInstruction*>(instruction)) {
        addUse(assignInstruction->left);
        addUse(assignInstruction->right);
    } else if (auto *getInstruction = dynamic_cast<ArrayGetInstruction*>(instruction)) {
        addUse(getInstruction->array);
        addUse(getInstruction->index);
    } else if (auto *setInstruction = dynamic_cast<ArraySetInstruction*>(instruction)) {
        addUse(setInstruction->array);
        addUse(setInstruction->index);
        addUse(setInstruction->value);
    } else if (auto *lengthInstruction = dynamic_cast<LengthInstruction*>(instruction)) {
        addUse(lengthInstruction->array);
    } else if (auto *copyInstruction = dynamic_cast<ArrayCopyInstruction*>(instruction)) {
        addUse(copyInstruction->array);
    } else if (auto *callInstruction = dynamic_cast<CallInstruction*>(instruction)) {
        for (Operand argument : callInstruction->arguments) addUse(argument);
    } else if (auto *cmpInstruction = dynamic_cast<IfCmpInstruction*>(instruction)) {
        addUse(cmpInstruction->left);
        addUse(cmpInstruction->right);
    } else if (auto *valueInstruction = dynamic_cast<IfValueInstruction*>(instruction)) {
        addUse(valueInstruction->condition);
    } else if (auto *returnInstruction = dynamic_cast<ReturnInstruction*>(instruction)) {
        for (Operand value : returnInstruction->values) addUse(value);
    }
}

void localDCE(Block &block, uint32_t countLocalVars) {
    bool changed = true;
    while (changed) {
        changed = false;
        std::unordered_set<Operand> live;

        for (auto iterator = block.Instructions.rbegin();
             iterator != block.Instructions.rend(); ++iterator) {
            Instruction *instruction = iterator->get();
            bool sideEffect = isSideEffect(instruction);

            Operand defined = -1;
            if (auto *assignInstruction = dynamic_cast<AssignInstruction*>(instruction))
                defined = assignInstruction->target;
            else if (auto *getInstruction = dynamic_cast<ArrayGetInstruction*>(instruction))
                defined = getInstruction->target;
            else if (auto *lengthInstruction = dynamic_cast<LengthInstruction*>(instruction))
                defined = lengthInstruction->target;

            bool isTemp = defined >= static_cast<Operand>(countLocalVars);
            if (defined >= 0 && isTemp && !sideEffect && !live.count(defined)) {
                iterator->reset();
                changed = true;
                continue;
            }

            if (defined >= 0) live.erase(defined);
            collectUses(instruction, live);
        }

        block.Instructions.erase(
            std::remove(block.Instructions.begin(), block.Instructions.end(), nullptr),
            block.Instructions.end());
    }
}

void collectDefUse(Instruction *instruction,
                   std::unordered_set<int32_t> &definitions,
                   std::unordered_set<int32_t> &uses) {
    auto addUse = [&](Operand operand) {
        if (operand >= 0) uses.insert(operand);
    };
    auto addDefinition = [&](Operand operand) {
        if (operand >= 0) definitions.insert(operand);
    };

    if (auto *assignInstruction = dynamic_cast<AssignInstruction*>(instruction)) {
        addDefinition(assignInstruction->target);
        addUse(assignInstruction->left);
        addUse(assignInstruction->right);
    } else if (auto *getInstruction = dynamic_cast<ArrayGetInstruction*>(instruction)) {
        addDefinition(getInstruction->target);
        addUse(getInstruction->array);
        addUse(getInstruction->index);
    } else if (auto *setInstruction = dynamic_cast<ArraySetInstruction*>(instruction)) {
        addUse(setInstruction->array);
        addUse(setInstruction->index);
        addUse(setInstruction->value);
    } else if (auto *lengthInstruction = dynamic_cast<LengthInstruction*>(instruction)) {
        addDefinition(lengthInstruction->target);
        addUse(lengthInstruction->array);
    } else if (auto *copyInstruction = dynamic_cast<ArrayCopyInstruction*>(instruction)) {
        addUse(copyInstruction->array);
    } else if (auto *callInstruction = dynamic_cast<CallInstruction*>(instruction)) {
        for (Operand target : callInstruction->targets) addDefinition(target);
        for (Operand argument : callInstruction->arguments) addUse(argument);
    } else if (auto *cmpInstruction = dynamic_cast<IfCmpInstruction*>(instruction)) {
        addUse(cmpInstruction->left);
        addUse(cmpInstruction->right);
    } else if (auto *valueInstruction = dynamic_cast<IfValueInstruction*>(instruction)) {
        addUse(valueInstruction->condition);
    } else if (auto *returnInstruction = dynamic_cast<ReturnInstruction*>(instruction)) {
        for (Operand value : returnInstruction->values) addUse(value);
    }
}

} // namespace

int32_t greedyColoring(Function &function, std::unordered_map<int32_t, int32_t> &mapping) {
    std::unordered_map<int32_t, std::unordered_set<int32_t>> adjacency;
    std::unordered_set<int32_t> nodes;

    for (Block &block : function.blocks) {
        std::unordered_set<int32_t> live;
        for (auto iterator = block.Instructions.rbegin();
             iterator != block.Instructions.rend(); ++iterator) {
            Instruction *instruction = iterator->get();
            std::unordered_set<int32_t> definitions, uses;
            collectDefUse(instruction, definitions, uses);

            for (int32_t used : uses) live.insert(used);
            for (int32_t defined : definitions) {
                nodes.insert(defined);
                for (int32_t living : live) {
                    if (living != defined) {
                        nodes.insert(living);
                        adjacency[defined].insert(living);
                        adjacency[living].insert(defined);
                    }
                }
                live.erase(defined);
            }
        }
    }

    std::vector<int32_t> order(nodes.begin(), nodes.end());
    std::sort(order.begin(), order.end(), [&](int32_t first, int32_t second) {
        return adjacency[first].size() > adjacency[second].size();
    });

    std::unordered_map<int32_t, int32_t> color;
    int32_t maxColor = -1;
    for (int32_t node : order) {
        std::unordered_set<int32_t> usedColors;
        for (int32_t neighbor : adjacency[node])
            if (color.count(neighbor)) usedColors.insert(color[neighbor]);
        int32_t currentColor = 0;
        while (usedColors.count(currentColor)) currentColor++;
        color[node] = currentColor;
        maxColor = std::max(maxColor, currentColor);
    }

    mapping = color;
    return maxColor + 1;
}

void optimizeBlock(Block &block, uint32_t countLocalVars) {
    simplifyConstants(block);
    localCSE(block);
    simplifyConstants(block);
    localDCE(block, countLocalVars);
}

void optimizeFunction(Function &function) {
    for (Block &block : function.blocks)
        optimizeBlock(block, function.countLocalVars);
}

void optimizeModule(std::vector<Block> &IRModule, uint32_t countLocalVars) {
    for (Block &block : IRModule)
        optimizeBlock(block, countLocalVars);
}

} // namespace IR