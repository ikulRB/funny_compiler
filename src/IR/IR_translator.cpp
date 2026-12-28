#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "IR_translator.h"

namespace IR {

namespace {

struct FuncContext {
    Function &function;
    uint32_t  blockId;
    uint32_t  countTempVars;
};

void emit(FuncContext &context, std::unique_ptr<Instruction> instruction) {
    context.function.blocks[context.blockId].Instructions.push_back(std::move(instruction));
}

Operand newTemp(FuncContext &context) {
    return operandLocal(static_cast<int32_t>(context.countTempVars++));
}

Operand slotOperand(int32_t slotIndex) {
    return operandLocal(slotIndex);
}

uint32_t newBlock(FuncContext &context) {
    uint32_t blockId = static_cast<uint32_t>(context.function.blocks.size());
    context.function.blocks.emplace_back(blockId);
    return blockId;
}

Operand translateExpr(FuncContext &context, parser::ExprNode *node);
void translateStatement(FuncContext &context, parser::StatementNode *node);
void emitBranch(FuncContext &context, parser::BoolExprNode *condition,
                uint32_t trueTarget, uint32_t falseTarget);

Operand translateCallExpr(FuncContext &context, parser::CallNode *node) {
    if (node->ident == "length") {
        Operand result = newTemp(context);
        Operand argument = node->args.empty()
            ? operandConstant(0)
            : translateExpr(context, node->args[0]);
        emit(context, std::make_unique<LengthInstruction>(result, argument));
        return result;
    }

    std::vector<Operand> arguments;
    arguments.reserve(node->args.size());
    for (parser::ExprNode *argument : node->args)
        arguments.push_back(translateExpr(context, argument));

    Operand result = newTemp(context);
    emit(context, std::make_unique<CallInstruction>(
        std::vector<Operand>{ result }, node->ident, std::move(arguments)));
    return result;
}

Operand translateExpr(FuncContext &context, parser::ExprNode *node) {
    if (node == nullptr) return operandConstant(0);

    if (auto *number = dynamic_cast<parser::NumberNode*>(node))
        return operandConstant(static_cast<int32_t>(number->value));

    if (auto *variable = dynamic_cast<parser::VarNode*>(node))
        return slotOperand(variable->slotIndex);

    if (auto *array = dynamic_cast<parser::ArrayAccessNode*>(node)) {
        if (array->indexes.empty()) return operandConstant(0);

        Operand currentOperand = slotOperand(array->slotIndex);
        for (parser::ExprNode *indexExpression : array->indexes) {
            Operand indexOperand = translateExpr(context, indexExpression);
            Operand result = newTemp(context);
            emit(context, std::make_unique<ArrayGetInstruction>(
                result, currentOperand, indexOperand));
            currentOperand = result;
        }
        return currentOperand;
    }

    if (auto *binary = dynamic_cast<parser::BinOpNode*>(node)) {
        Operand leftOperand = translateExpr(context, binary->left);
        Operand rightOperand = translateExpr(context, binary->right);

        AssignInstruction::Op op;
        switch (binary->op) {
            case '+': op = AssignInstruction::ADD; break;
            case '-': op = AssignInstruction::SUB; break;
            case '*': op = AssignInstruction::MUL; break;
            case '/': op = AssignInstruction::DIV; break;
            default:  return operandConstant(0);
        }

        Operand result = newTemp(context);
        emit(context, std::make_unique<AssignInstruction>(
            result, leftOperand, op, rightOperand));
        return result;
    }

    if (auto *unary = dynamic_cast<parser::UnaryOpNode*>(node)) {
        Operand operand = translateExpr(context, unary->operand);
        if (unary->op == '-') {
            Operand result = newTemp(context);
            emit(context, std::make_unique<AssignInstruction>(
                result, operand, AssignInstruction::NEG, operandConstant(0)));
            return result;
        }
        return operand;
    }

    if (auto *call = dynamic_cast<parser::CallNode*>(node))
        return translateCallExpr(context, call);

    return operandConstant(0);
}

void emitComparisonBranch(FuncContext &context, parser::ComparisonNode *node,
                          uint32_t trueTarget, uint32_t falseTarget) {
    Operand leftOperand = translateExpr(context, node->left);
    Operand rightOperand = translateExpr(context, node->right);

    IfCmpInstruction::Op op;
    switch (node->op) {
        case parser::ComparisonNode::EQ:  op = IfCmpInstruction::EQ;  break;
        case parser::ComparisonNode::NEQ: op = IfCmpInstruction::NEQ; break;
        case parser::ComparisonNode::LT:  op = IfCmpInstruction::LT;  break;
        case parser::ComparisonNode::LE:  op = IfCmpInstruction::LE;  break;
        case parser::ComparisonNode::GT:  op = IfCmpInstruction::GT;  break;
        case parser::ComparisonNode::GE:  op = IfCmpInstruction::GE;  break;
        default: return;
    }
    emit(context, std::make_unique<IfCmpInstruction>(
        trueTarget, leftOperand, op, rightOperand));
    emit(context, std::make_unique<GoToInstruction>(falseTarget));
}

void emitLogicBranch(FuncContext &context, parser::LogicNode *node,
                     uint32_t trueTarget, uint32_t falseTarget) {
    switch (node->op) {
        case parser::LogicNode::NOT:
            emitBranch(context, node->operands[0], falseTarget, trueTarget);
            return;

        case parser::LogicNode::AND: {
            uint32_t middleBlock = newBlock(context);
            emitBranch(context, node->operands[0], middleBlock, falseTarget);
            context.blockId = middleBlock;
            emitBranch(context, node->operands[1], trueTarget, falseTarget);
            return;
        }
        case parser::LogicNode::OR: {
            uint32_t middleBlock = newBlock(context);
            emitBranch(context, node->operands[0], trueTarget, middleBlock);
            context.blockId = middleBlock;
            emitBranch(context, node->operands[1], trueTarget, falseTarget);
            return;
        }
        case parser::LogicNode::IMPLICATION: {
            uint32_t middleBlock = newBlock(context);
            emitBranch(context, node->operands[0], middleBlock, trueTarget);
            context.blockId = middleBlock;
            emitBranch(context, node->operands[1], trueTarget, falseTarget);
            return;
        }
        default: return;
    }
}

void emitBranch(FuncContext &context, parser::BoolExprNode *condition,
                uint32_t trueTarget, uint32_t falseTarget) {
    if (condition == nullptr) {
        emit(context, std::make_unique<GoToInstruction>(falseTarget));
        return;
    }

    if (auto *boolean = dynamic_cast<parser::BoolNode*>(condition)) {
        emit(context, std::make_unique<GoToInstruction>(
            boolean->value ? trueTarget : falseTarget));
        return;
    }
    if (auto *comparison = dynamic_cast<parser::ComparisonNode*>(condition)) {
        emitComparisonBranch(context, comparison, trueTarget, falseTarget);
        return;
    }
    if (auto *logic = dynamic_cast<parser::LogicNode*>(condition)) {
        emitLogicBranch(context, logic, trueTarget, falseTarget);
        return;
    }
    emit(context, std::make_unique<GoToInstruction>(falseTarget));
}

void translateMultipleReturnAssignment(FuncContext &context, parser::AssignNode *node) {
    auto *call = dynamic_cast<parser::CallNode*>(node->value);
    if (call == nullptr) return;

    std::vector<Operand> arguments;
    arguments.reserve(call->args.size());
    for (parser::ExprNode *argument : call->args)
        arguments.push_back(translateExpr(context, argument));

    std::vector<Operand> targets;
    targets.reserve(node->target.size());
    for (parser::AssignableNode *target : node->target)
        targets.push_back(slotOperand(target->slotIndex));

    emit(context, std::make_unique<CallInstruction>(
        std::move(targets), call->ident, std::move(arguments)));
}

void translateArrayUpdate(FuncContext &context, parser::AssignNode *node) {
    auto *target = static_cast<parser::ArrayAccessNode*>(node->target[0]);
    Operand arrayOperand = slotOperand(target->slotIndex);
    Operand indexOperand = translateExpr(context, target->indexes[0]);
    Operand valueOperand = translateExpr(context, node->value);
    emit(context, std::make_unique<ArraySetInstruction>(
        arrayOperand, arrayOperand, indexOperand, valueOperand));
}

void translateSimpleAssignment(FuncContext &context, parser::AssignNode *node) {
    auto *target = static_cast<parser::VarNode*>(node->target[0]);
    Operand destinationOperand = slotOperand(target->slotIndex);

    if (node->isArrayCopy) {
        Operand sourceOperand = translateExpr(context, node->value);
        emit(context, std::make_unique<ArrayCopyInstruction>(
            destinationOperand, sourceOperand));
        return;
    }

    Operand valueOperand = translateExpr(context, node->value);
    emit(context, std::make_unique<AssignInstruction>(
        destinationOperand, valueOperand, AssignInstruction::COPY, operandConstant(0)));
}

void translateAssignment(FuncContext &context, parser::AssignNode *node) {
    if (node == nullptr) return;

    if (node->target.size() > 1) {
        translateMultipleReturnAssignment(context, node);
        return;
    }
    if (dynamic_cast<parser::ArrayAccessNode*>(node->target[0]) != nullptr) {
        translateArrayUpdate(context, node);
        return;
    }
    translateSimpleAssignment(context, node);
}

void translateBlock(FuncContext &context, parser::BlockNode *node) {
    for (parser::StatementNode *statement : node->nodes)
        if (statement != nullptr)
            translateStatement(context, statement);
}

void translateIf(FuncContext &context, parser::IfNode *node) {
    uint32_t thenBlock  = newBlock(context);
    uint32_t elseBlock  = newBlock(context);
    uint32_t mergeBlock = newBlock(context);

    emitBranch(context, node->condition, thenBlock, elseBlock);

    context.blockId = thenBlock;
    if (node->thenNode != nullptr) translateStatement(context, node->thenNode);
    emit(context, std::make_unique<GoToInstruction>(mergeBlock));

    context.blockId = elseBlock;
    if (node->elseNode != nullptr) translateStatement(context, node->elseNode);
    emit(context, std::make_unique<GoToInstruction>(mergeBlock));

    context.blockId = mergeBlock;
}

void translateWhile(FuncContext &context, parser::WhileNode *node) {
    uint32_t headBlock = newBlock(context);
    uint32_t bodyBlock = newBlock(context);
    uint32_t exitBlock = newBlock(context);

    emit(context, std::make_unique<GoToInstruction>(headBlock));

    context.blockId = headBlock;
    emitBranch(context, node->condition, bodyBlock, exitBlock);

    context.blockId = bodyBlock;
    if (node->body != nullptr) translateStatement(context, node->body);
    emit(context, std::make_unique<GoToInstruction>(headBlock));

    context.blockId = exitBlock;
}

void translateStatement(FuncContext &context, parser::StatementNode *node) {
    if (node == nullptr) return;

    if (auto *block = dynamic_cast<parser::BlockNode*>(node)) {
        translateBlock(context, block);
        return;
    }
    if (auto *assignment = dynamic_cast<parser::AssignNode*>(node)) {
        translateAssignment(context, assignment);
        return;
    }
    if (auto *ifNode = dynamic_cast<parser::IfNode*>(node)) {
        translateIf(context, ifNode);
        return;
    }
    if (auto *whileNode = dynamic_cast<parser::WhileNode*>(node)) {
        translateWhile(context, whileNode);
        return;
    }
}

Function translateFunction(parser::FunctionNode *functionNode) {
    Function function;
    function.ident = functionNode->ident;
    function.countParams = static_cast<uint32_t>(functionNode->params.size());
    function.countLocalVars = static_cast<uint32_t>(functionNode->localTable.size());

    for (parser::ParamNode *parameter : functionNode->params) {
        function.paramTypes.push_back(
            parameter && parameter->type ? parameter->type->type
                                         : parser::TypeNode::Type::INTEGER);
        function.paramDims.push_back(
            parameter && parameter->type ? parameter->type->dims : 0);
    }

    for (parser::ParamNode *returnValue : functionNode->returns) {
        function.returnTypes.push_back(
            returnValue && returnValue->type ? returnValue->type->type
                                             : parser::TypeNode::Type::INTEGER);
        function.returnDims.push_back(
            returnValue && returnValue->type ? returnValue->type->dims : 0);
    }

    function.slotTypes.resize(function.countLocalVars);
    function.slotDims.resize(function.countLocalVars);
    for (uint32_t slot = 0; slot < function.countLocalVars; slot++) {
        function.slotTypes[slot] = functionNode->localTable[slot].type;
        function.slotDims[slot]  = functionNode->localTable[slot].dims;
    }

    function.blocks.emplace_back(0);
    FuncContext context{ function, 0, function.countLocalVars };

    if (functionNode->body != nullptr)
        translateStatement(context, functionNode->body);

    std::vector<Operand> returnValues;
    returnValues.reserve(functionNode->returns.size());
    for (parser::ParamNode *returnValue : functionNode->returns)
        returnValues.push_back(slotOperand(returnValue->slotIndex));

    emit(context, std::make_unique<ReturnInstruction>(std::move(returnValues)));

    function.countTempVars = context.countTempVars - function.countLocalVars;
    return function;
}

} // namespace

Module translateModule(parser::ModuleNode *module,
                       const std::unordered_map<std::string, bool> &flags) {
    (void)flags;
    Module result;
    if (module == nullptr) return result;

    for (parser::TopLevelNode *topLevel : module->nodes) {
        if (topLevel == nullptr) continue;
        if (auto *functionNode = dynamic_cast<parser::FunctionNode*>(topLevel))
            result.functions.push_back(translateFunction(functionNode));
    }
    return result;
}

} // namespace IR