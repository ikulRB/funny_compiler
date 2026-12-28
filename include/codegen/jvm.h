#ifndef CODEGEN_JVM_H
#define CODEGEN_JVM_H

#include <string>
#include <unordered_map>

#include "IR_translator.h"

namespace codegen {

std::string generateJVMClass(const IR::Module &module,
                             const std::string &className,
                             const std::string &baseDir,
                             const std::unordered_map<std::string, bool> &flags);

} // namespace codegen

#endif // CODEGEN_JVM_H