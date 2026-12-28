#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "jvm.h"
#include "cppasm/cppasm.hpp"

namespace codegen {

namespace {

using namespace cppasm;

bool isAggregate(uint32_t dims) {
    return dims > 0;
}

bool isArrayOfArrays(uint32_t dims) {
    return dims >= 2;
}

std::string typeDesc(parser::TypeNode::Type type, uint32_t dims) {
    (void)type;
    if (dims == 0) return "I";
    if (dims == 1) return "LImmutableIntArray;";

    std::string descriptor;
    for (uint32_t level = 1; level < dims; level++) descriptor += "[";
    descriptor += "LImmutableIntArray;";
    return descriptor;
}

parser::TypeNode::Type slotType(const IR::Function &function, IR::Operand operand) {
    if (operand < 0) return parser::TypeNode::Type::INTEGER;
    if (static_cast<size_t>(operand) < function.slotTypes.size())
        return function.slotTypes[operand];
    return parser::TypeNode::Type::INTEGER;
}

uint32_t slotDims(const IR::Function &function, IR::Operand operand) {
    if (operand < 0) return 0;
    if (static_cast<size_t>(operand) < function.slotDims.size())
        return function.slotDims[operand];
    return 0;
}

std::string resultClassName(const std::string &functionName) {
    return functionName + "Result";
}

void loadInt(CodeBuilder &code, IR::Operand operand) {
    if (operand < 0) code.iconst(IR::operandConstValue(operand));
    else code.iload(static_cast<uint16_t>(operand));
}

void storeInt(CodeBuilder &code, IR::Operand operand) {
    if (operand >= 0) code.istore(static_cast<uint16_t>(operand));
}

void loadAny(CodeBuilder &code, const IR::Function &function, IR::Operand operand) {
    if (operand < 0) {
        code.iconst(IR::operandConstValue(operand));
        return;
    }
    if (isAggregate(slotDims(function, operand)))
        code.aload(static_cast<uint16_t>(operand));
    else
        code.iload(static_cast<uint16_t>(operand));
}

void storeAny(CodeBuilder &code, const IR::Function &function, IR::Operand operand) {
    if (operand < 0) return;
    if (isAggregate(slotDims(function, operand)))
        code.astore(static_cast<uint16_t>(operand));
    else
        code.istore(static_cast<uint16_t>(operand));
}

void emitEmptyIntArray(CodeBuilder &code) {
    code.iconst(0)
        .newarray(10)
        .invokestatic("ImmutableIntArray", "of", "([I)LImmutableIntArray;");
}

void emitEmptyRefArray(CodeBuilder &code, uint32_t dims) {
    (void)dims;
    code.iconst(0).anewarray("ImmutableIntArray");
}

void emitCmpBranch(CodeBuilder &code, IR::IfCmpInstruction *instruction, LabelId targetLabel) {
    loadInt(code, instruction->left);
    loadInt(code, instruction->right);

    switch (instruction->op) {
        case IR::IfCmpInstruction::EQ:  code.if_icmpeq(targetLabel); break;
        case IR::IfCmpInstruction::NEQ: code.if_icmpne(targetLabel); break;
        case IR::IfCmpInstruction::LT:  code.if_icmplt(targetLabel); break;
        case IR::IfCmpInstruction::LE:  code.if_icmple(targetLabel); break;
        case IR::IfCmpInstruction::GT:  code.if_icmpgt(targetLabel); break;
        case IR::IfCmpInstruction::GE:  code.if_icmpge(targetLabel); break;
    }
}

void generateResultClass(const std::string &baseDir, const IR::Function &function) {
    ClassWriter classWriter(WriterFlags::ComputeFrames);
    std::string className = resultClassName(function.ident);

    std::string constructorDescriptor = "(";
    for (size_t index = 0; index < function.returnTypes.size(); index++) {
        uint32_t dims = index < function.returnDims.size() ? function.returnDims[index] : 0;
        constructorDescriptor += typeDesc(function.returnTypes[index], dims);
    }
    constructorDescriptor += ")V";

    auto members = ClassBuilder::create(classWriter, ClassVersion::Java8,
                                        AccessFlags::ACC_PUBLIC | AccessFlags::ACC_FINAL,
                                        className)
        .members();

    for (size_t index = 0; index < function.returnTypes.size(); index++) {
        uint32_t dims = index < function.returnDims.size() ? function.returnDims[index] : 0;
        members.field(AccessFlags::ACC_PUBLIC | AccessFlags::ACC_FINAL,
                      "v" + std::to_string(index),
                      typeDesc(function.returnTypes[index], dims));
    }

    members.method(AccessFlags::ACC_PUBLIC, "<init>", constructorDescriptor,
                   [&](CodeBuilder &code) {
        code.aload(0).invokespecial("java/lang/Object", "<init>", "()V");

        uint16_t slot = 1;
        for (size_t index = 0; index < function.returnTypes.size(); index++) {
            uint32_t dims = index < function.returnDims.size() ? function.returnDims[index] : 0;
            code.aload(0);
            if (isAggregate(dims)) code.aload(slot);
            else code.iload(slot);
            slot++;
            code.putfield(className, "v" + std::to_string(index),
                          typeDesc(function.returnTypes[index], dims));
        }
        code.vreturn();
    });

    members.build();

    auto bytes = classWriter.toByteArray();
    if (!bytes) throw std::runtime_error("cppasm: toByteArray failed");
    writeFileBytes(std::filesystem::path(baseDir) / (className + ".class"), bytes.value());
}

} // namespace

std::string generateJVMClass(const IR::Module &module,
                             const std::string &className,
                             const std::string &baseDir,
                             const std::unordered_map<std::string, bool> &flags) {
    (void)flags;

    ClassWriter classWriter(WriterFlags::ComputeFrames);

    auto members = ClassBuilder::create(classWriter, ClassVersion::Java8,
                                        AccessFlags::ACC_PUBLIC | AccessFlags::ACC_FINAL,
                                        className)
        .members()
        .defaultConstructor();

    for (const IR::Function &function : module.functions)
        if (function.returnTypes.size() > 1)
            generateResultClass(baseDir, function);

    struct FunctionSignature {
        std::vector<parser::TypeNode::Type> paramTypes;
        std::vector<uint32_t>               paramDims;
        std::vector<parser::TypeNode::Type> returnTypes;
        std::vector<uint32_t>               returnDims;
    };

    std::unordered_map<std::string, FunctionSignature> signatures;
    for (const IR::Function &function : module.functions) {
        signatures[function.ident] = FunctionSignature{
            function.paramTypes, function.paramDims,
            function.returnTypes, function.returnDims
        };
    }

    for (const IR::Function &function : module.functions) {
        std::string descriptor = "(";
        for (size_t index = 0; index < function.paramTypes.size(); index++) {
            uint32_t dims = index < function.paramDims.size() ? function.paramDims[index] : 0;
            descriptor += typeDesc(function.paramTypes[index], dims);
        }
        descriptor += ")";

        if (function.returnTypes.empty())
            descriptor += "V";
        else if (function.returnTypes.size() == 1) {
            uint32_t dims = function.returnDims.empty() ? 0 : function.returnDims[0];
            descriptor += typeDesc(function.returnTypes[0], dims);
        } else {
            descriptor += "L" + resultClassName(function.ident) + ";";
        }

        uint32_t tempSlot = std::max(function.countLocalVars, function.countParams);
        uint32_t tempSlot2 = tempSlot + 1;

        members.method(AccessFlags::ACC_PUBLIC | AccessFlags::ACC_STATIC,
                       function.ident, descriptor, [&](CodeBuilder &code) {
            std::unordered_map<uint32_t, LabelId> labels;
            for (const IR::Block &block : function.blocks)
                labels[block.ID] = code.newLabel();

            for (uint32_t slot = function.countParams; slot < function.countLocalVars; slot++) {
                uint32_t dims = slot < function.slotDims.size() ? function.slotDims[slot] : 0;
                if (dims == 1) {
                    emitEmptyIntArray(code);
                    code.astore(static_cast<uint16_t>(slot));
                } else if (dims >= 2) {
                    emitEmptyRefArray(code, dims);
                    code.astore(static_cast<uint16_t>(slot));
                } else {
                    code.iconst(0).istore(static_cast<uint16_t>(slot));
                }
            }

            for (const IR::Block &block : function.blocks) {
                code.label(labels[block.ID]);

                for (const auto &instructionPointer : block.Instructions) {
                    IR::Instruction *instruction = instructionPointer.get();

                    if (auto *assignInstruction =
                            dynamic_cast<IR::AssignInstruction*>(instruction)) {
                        if (assignInstruction->op == IR::AssignInstruction::NEG) {
                            loadInt(code, assignInstruction->left);
                            code.ineg();
                        } else if (assignInstruction->op == IR::AssignInstruction::COPY) {
                            loadAny(code, function, assignInstruction->left);
                        } else {
                            loadInt(code, assignInstruction->left);
                            loadInt(code, assignInstruction->right);
                            switch (assignInstruction->op) {
                                case IR::AssignInstruction::ADD: code.iadd(); break;
                                case IR::AssignInstruction::SUB: code.isub(); break;
                                case IR::AssignInstruction::MUL: code.imul(); break;
                                case IR::AssignInstruction::DIV: code.idiv(); break;
                                default: break;
                            }
                        }
                        storeAny(code, function, assignInstruction->target);
                    } else if (auto *getInstruction =
                                   dynamic_cast<IR::ArrayGetInstruction*>(instruction)) {
                        uint32_t dims = slotDims(function, getInstruction->array);
                        if (isArrayOfArrays(dims)) {
                            code.aload(static_cast<uint16_t>(getInstruction->array));
                            loadInt(code, getInstruction->index);
                            code.aaload();
                            code.astore(static_cast<uint16_t>(getInstruction->target));
                        } else {
                            loadAny(code, function, getInstruction->array);
                            loadInt(code, getInstruction->index);
                            code.invokevirtual("ImmutableIntArray", "get", "(I)I");
                            storeInt(code, getInstruction->target);
                        }
                    } else if (auto *setInstruction =
                                   dynamic_cast<IR::ArraySetInstruction*>(instruction)) {
                        uint32_t dims = slotDims(function, setInstruction->array);
                        if (isArrayOfArrays(dims)) {
                            code.aload(static_cast<uint16_t>(setInstruction->array))
                                .invokevirtual("java/lang/Object", "clone",
                                               "()Ljava/lang/Object;")
                                .checkcast("[LImmutableIntArray;")
                                .astore(static_cast<uint16_t>(tempSlot2));
                            code.aload(static_cast<uint16_t>(tempSlot2));
                            loadInt(code, setInstruction->index);
                            loadAny(code, function, setInstruction->value);
                            code.aastore();
                            code.aload(static_cast<uint16_t>(tempSlot2));
                            code.astore(static_cast<uint16_t>(setInstruction->array));
                        } else {
                            loadAny(code, function, setInstruction->array);
                            loadInt(code, setInstruction->index);
                            loadInt(code, setInstruction->value);
                            code.invokevirtual("ImmutableIntArray", "with",
                                               "(II)LImmutableIntArray;");
                            storeAny(code, function, setInstruction->target);
                        }
                    } else if (auto *lengthInstruction =
                                   dynamic_cast<IR::LengthInstruction*>(instruction)) {
                        uint32_t dims = slotDims(function, lengthInstruction->array);
                        if (isArrayOfArrays(dims)) {
                            code.aload(static_cast<uint16_t>(lengthInstruction->array))
                                .arraylength();
                        } else {
                            loadAny(code, function, lengthInstruction->array);
                            code.invokevirtual("ImmutableIntArray", "length", "()I");
                        }
                        storeInt(code, lengthInstruction->target);
                    } else if (auto *copyInstruction =
                                   dynamic_cast<IR::ArrayCopyInstruction*>(instruction)) {
                        uint32_t dims = slotDims(function, copyInstruction->array);
                        if (isArrayOfArrays(dims)) {
                            code.aload(static_cast<uint16_t>(copyInstruction->array))
                                .invokevirtual("java/lang/Object", "clone",
                                               "()Ljava/lang/Object;")
                                .checkcast("[LImmutableIntArray;")
                                .astore(static_cast<uint16_t>(copyInstruction->target));
                        } else {
                            loadAny(code, function, copyInstruction->array);
                            storeAny(code, function, copyInstruction->target);
                        }
                    } else if (auto *callInstruction =
                                   dynamic_cast<IR::CallInstruction*>(instruction)) {
                        auto signatureIterator = signatures.find(callInstruction->ident);
                        std::vector<parser::TypeNode::Type> paramTypes;
                        std::vector<uint32_t> paramDims;
                        std::vector<parser::TypeNode::Type> returnTypes;
                        std::vector<uint32_t> returnDims;

                        if (signatureIterator != signatures.end()) {
                            paramTypes  = signatureIterator->second.paramTypes;
                            paramDims   = signatureIterator->second.paramDims;
                            returnTypes = signatureIterator->second.returnTypes;
                            returnDims  = signatureIterator->second.returnDims;
                        }

                        for (size_t argumentIndex = 0;
                             argumentIndex < callInstruction->arguments.size();
                             argumentIndex++) {
                            uint32_t dims = argumentIndex < paramDims.size()
                                ? paramDims[argumentIndex] : 0;
                            if (isAggregate(dims))
                                loadAny(code, function,
                                        callInstruction->arguments[argumentIndex]);
                            else
                                loadInt(code, callInstruction->arguments[argumentIndex]);
                        }

                        std::string callDescriptor = "(";
                        for (size_t index = 0; index < paramTypes.size(); index++) {
                            uint32_t dims = index < paramDims.size() ? paramDims[index] : 0;
                            callDescriptor += typeDesc(paramTypes[index], dims);
                        }
                        for (size_t index = paramTypes.size();
                             index < callInstruction->arguments.size(); index++)
                            callDescriptor += "I";
                        callDescriptor += ")";

                        if (returnTypes.empty()) callDescriptor += "V";
                        else if (returnTypes.size() == 1) {
                            uint32_t dims = returnDims.empty() ? 0 : returnDims[0];
                            callDescriptor += typeDesc(returnTypes[0], dims);
                        } else {
                            callDescriptor += "L" + resultClassName(callInstruction->ident) + ";";
                        }

                        code.invokestatic(className, callInstruction->ident, callDescriptor);

                        if (callInstruction->targets.size() == 1) {
                            storeAny(code, function, callInstruction->targets[0]);
                        } else if (callInstruction->targets.size() > 1) {
                            code.astore(static_cast<uint16_t>(tempSlot));
                            for (size_t targetIndex = 0;
                                 targetIndex < callInstruction->targets.size() &&
                                 targetIndex < returnTypes.size();
                                 targetIndex++) {
                                uint32_t dims = targetIndex < returnDims.size()
                                    ? returnDims[targetIndex] : 0;
                                code.aload(static_cast<uint16_t>(tempSlot));
                                code.getfield(resultClassName(callInstruction->ident),
                                              "v" + std::to_string(targetIndex),
                                              typeDesc(returnTypes[targetIndex], dims));
                                storeAny(code, function,
                                         callInstruction->targets[targetIndex]);
                            }
                        }
                    } else if (auto *gotoInstruction =
                                   dynamic_cast<IR::GoToInstruction*>(instruction)) {
                        code.goto_(labels[gotoInstruction->blockId]);
                    } else if (auto *valueInstruction =
                                   dynamic_cast<IR::IfValueInstruction*>(instruction)) {
                        loadInt(code, valueInstruction->condition);
                        code.ifne(labels[valueInstruction->gotoId]);
                    } else if (auto *cmpInstruction =
                                   dynamic_cast<IR::IfCmpInstruction*>(instruction)) {
                        emitCmpBranch(code, cmpInstruction, labels[cmpInstruction->gotoId]);
                    } else if (auto *returnInstruction =
                                   dynamic_cast<IR::ReturnInstruction*>(instruction)) {
                        if (returnInstruction->values.empty()) {
                            code.vreturn();
                        } else if (returnInstruction->values.size() == 1) {
                            uint32_t dims = slotDims(function, returnInstruction->values[0]);
                            if (isAggregate(dims)) {
                                loadAny(code, function, returnInstruction->values[0]);
                                code.areturn();
                            } else {
                                loadInt(code, returnInstruction->values[0]);
                                code.ireturn();
                            }
                        } else {
                            std::string resultName = resultClassName(function.ident);
                            code.new_(resultName).dup();
                            for (IR::Operand value : returnInstruction->values)
                                loadAny(code, function, value);

                            std::string constructorDescriptor = "(";
                            for (size_t index = 0; index < function.returnTypes.size(); index++) {
                                uint32_t dims = index < function.returnDims.size()
                                    ? function.returnDims[index] : 0;
                                constructorDescriptor +=
                                    typeDesc(function.returnTypes[index], dims);
                            }
                            constructorDescriptor += ")V";
                            code.invokespecial(resultName, "<init>", constructorDescriptor);
                            code.areturn();
                        }
                    }
                }
            }

            bool endsWithTerminator = false;
            if (!function.blocks.empty() &&
                !function.blocks.back().Instructions.empty()) {
                IR::Instruction *lastInstruction =
                    function.blocks.back().Instructions.back().get();
                endsWithTerminator = dynamic_cast<IR::ReturnInstruction*>(lastInstruction) ||
                                     dynamic_cast<IR::GoToInstruction*>(lastInstruction) ||
                                     dynamic_cast<IR::IfCmpInstruction*>(lastInstruction) ||
                                     dynamic_cast<IR::IfValueInstruction*>(lastInstruction);
            }

            if (!endsWithTerminator) {
                if (function.returnTypes.empty()) {
                    code.vreturn();
                } else if (function.returnTypes.size() == 1) {
                    uint32_t dims = function.returnDims.empty() ? 0 : function.returnDims[0];
                    if (dims == 1) {
                        emitEmptyIntArray(code);
                        code.areturn();
                    } else if (dims >= 2) {
                        emitEmptyRefArray(code, dims);
                        code.areturn();
                    } else {
                        code.iconst(0).ireturn();
                    }
                } else {
                    std::string resultName = resultClassName(function.ident);
                    code.new_(resultName).dup();
                    for (size_t index = 0; index < function.returnTypes.size(); index++) {
                        uint32_t dims = index < function.returnDims.size()
                            ? function.returnDims[index] : 0;
                        if (dims == 1) emitEmptyIntArray(code);
                        else if (dims >= 2) emitEmptyRefArray(code, dims);
                        else code.iconst(0);
                    }
                    std::string constructorDescriptor = "(";
                    for (size_t index = 0; index < function.returnTypes.size(); index++) {
                        uint32_t dims = index < function.returnDims.size()
                            ? function.returnDims[index] : 0;
                        constructorDescriptor +=
                            typeDesc(function.returnTypes[index], dims);
                    }
                    constructorDescriptor += ")V";
                    code.invokespecial(resultName, "<init>", constructorDescriptor);
                    code.areturn();
                }
            }
        });
    }

    members.build();

    auto bytes = classWriter.toByteArray();
    if (!bytes) throw std::runtime_error("cppasm: toByteArray failed");

    std::string path =
        (std::filesystem::path(baseDir) / (className + ".class")).string();
    writeFileBytes(path, bytes.value());
    return path;
}

} // namespace codegen