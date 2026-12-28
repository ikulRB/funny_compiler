#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "IR_translator.h"

namespace IR {

void optimizeBlock(Block &block, uint32_t countLocalVars);
void optimizeFunction(Function &function);
void optimizeModule(std::vector<Block> &IRModule, uint32_t countLocalVars);

int32_t greedyColoring(Function &function, std::unordered_map<int32_t, int32_t> &mapping);

} // namespace IR

#endif