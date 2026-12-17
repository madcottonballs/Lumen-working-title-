#include "IRGeneratorInternal.hpp"

llvm::Function* lumen::detail::CodeGenerator::declareFunction(const FunctionDecStatement& definition) {
    if (definition.functionName == "main") {
        throw std::runtime_error("'main' is reserved");
    }
    if (definition.paramNames.size() != definition.paramTypes.size()) {
        throw std::runtime_error(
            "function '" + definition.functionName +
            "' has a different number of parameter names and types"
        );
    }

    std::vector<llvm::Type*> parameterTypes;
    for (const Token& parameter : definition.paramTypes) {
        parameterTypes.push_back(getFunctionType(parameter.value));
    }

    if (module->getFunction(definition.functionName)) {
        throw std::runtime_error(
            "function '" + definition.functionName + "' is defined more than once"
        );
    }

    llvm::FunctionType* functionType = llvm::FunctionType::get(
        getFunctionType(definition.functionType), parameterTypes, false
    );
    llvm::Function* function = llvm::Function::Create(
        functionType,
        llvm::Function::ExternalLinkage,
        definition.functionName,
        *module
    );

    auto parameterName = definition.paramNames.begin();
    for (llvm::Argument& argument : function->args()) {
        argument.setName(parameterName->value);
        ++parameterName;
    }
    return function;
}

void lumen::detail::CodeGenerator::generateFunctionBody(const FunctionDecStatement& definition) {
    llvm::Function* function = module->getFunction(definition.functionName);
    llvm::BasicBlock* entry =
        llvm::BasicBlock::Create(context, "entry", function);
    builder.SetInsertPoint(entry);

    auto savedVariables = std::move(variables);
    variables.clear();
    auto parameterName = definition.paramNames.begin();
    for (llvm::Argument& argument : function->args()) {
        llvm::AllocaInst* slot =
            builder.CreateAlloca(argument.getType(), nullptr, parameterName->value);
        builder.CreateStore(&argument, slot);
        variables.emplace(parameterName->value, slot);
        ++parameterName;
    }

    for (const auto& statement : definition.body) {
        if (currentBlockIsTerminated()) break;
        generateStatement(*statement);
    }
    if (!currentBlockIsTerminated()) {
        throw std::runtime_error(
            "function '" + definition.functionName + "' must return a value"
        );
    }
    variables = std::move(savedVariables);
}

llvm::Value* lumen::detail::CodeGenerator::generateIf(const IfStatement* definition) {
    llvm::Value* conditional = generateExpression(*(definition->expression));
    llvm::Function* currentFunction = builder.GetInsertBlock()->getParent();

    llvm::BasicBlock* thenBlock = llvm::BasicBlock::Create(context, "then", currentFunction);
    llvm::BasicBlock* mergeBlock = llvm::BasicBlock::Create(context, "merge", currentFunction);

    llvm::Value* returnValue = builder.CreateCondBr(conditional, thenBlock, mergeBlock); // if conditional, jump to then block, else jump to merge block
    
    builder.SetInsertPoint(thenBlock);

    for (const auto& statement : definition->body) {
        if (currentBlockIsTerminated()) {
            break;
        }
        generateStatement(*statement);
    }
    // a jump to the merge block is necessary even when it does cascade into merge automatically because llvm requires all blocks to have a terminator
    if (!currentBlockIsTerminated()) {
        builder.CreateBr(mergeBlock);
    }        

    builder.SetInsertPoint(mergeBlock);
    return returnValue;
}

llvm::Value* lumen::detail::CodeGenerator::generateWhile(const WhileStatement* definition) {
/*
========================== TARGET GENERATED IR ========================== 
Entry:
    Nop
    Nop
    br label %whileConditional
whileConditional:
    %res1 = icmp slt i32 %i, 10 ; slt = signed less than
    br i1 %res1, label %whileBody, label %mergeLoop
whileBody:
    Nop
    Nop
    br label %whileConditional
mergeLoop:
    Nop
    nop


*/
    llvm::Function* currentFunction = builder.GetInsertBlock()->getParent();

    llvm::BasicBlock* condBlock = llvm::BasicBlock::Create(context, "whileConditional", currentFunction);
    llvm::BasicBlock* bodyBlock = llvm::BasicBlock::Create(context, "whileBody", currentFunction);
    llvm::BasicBlock* mergeBlock = llvm::BasicBlock::Create(context, "whileMerge", currentFunction);

    builder.CreateBr(condBlock); // jump to the conditional block

    // build cond block
    builder.SetInsertPoint(condBlock);
    llvm::Value* conditional = generateExpression(*(definition->expression));
    llvm::Value* returnValue = builder.CreateCondBr(conditional, bodyBlock, mergeBlock); // if conditional, jump to then block, else jump to merge block
    
    // build body block
    builder.SetInsertPoint(bodyBlock);
    for (const auto& statement : definition->body) {
        if (currentBlockIsTerminated()) {
            break;
        }
        generateStatement(*statement);
    }
    builder.CreateBr(condBlock);

    builder.SetInsertPoint(mergeBlock);
    return returnValue;
}


llvm::Value* lumen::detail::CodeGenerator::generateIfElse(const IfElseStatement* definition) {
    llvm::Value* conditional = generateExpression(*(definition->expression));
    llvm::Function* currentFunction = builder.GetInsertBlock()->getParent();

    llvm::BasicBlock* thenBlock = llvm::BasicBlock::Create(context, "then", currentFunction);
    llvm::BasicBlock* elseBlock = llvm::BasicBlock::Create(context, "else", currentFunction);
    llvm::BasicBlock* mergeBlock = llvm::BasicBlock::Create(context, "merge", currentFunction);

    llvm::Value* returnValue = builder.CreateCondBr(conditional, thenBlock, elseBlock); // if conditional, jump to then block, else jump to else block
    

    // ======================================== generate then block ========================================
    // first we set the insert point to the then block, then generate the IR for all the statements in that block. At the end of the then block we jump to the merge block.
    builder.SetInsertPoint(thenBlock);

    for (const auto& statement : definition->Thenbody) {
        if (currentBlockIsTerminated()) {
            break;
        }
        generateStatement(*statement);
    }

    // a jump to the merge block is necessary even when it does cascade into merge automatically because llvm requires all blocks to have a terminator
    if (!currentBlockIsTerminated()) {
        builder.CreateBr(mergeBlock);
    }        

    // ======================================== generate else block ========================================
    // first we set the insert point to the else block, then generate the IR for all the statements in that block. At the end of the then block we jump to the merge block.
    builder.SetInsertPoint(elseBlock);
    for (const auto& statement : definition->Elsebody) {
        if (currentBlockIsTerminated()) {
            break;
        }
        generateStatement(*statement);
    }
    
    // a jump to the merge block is necessary even when it does cascade into merge automatically because llvm requires all blocks to have a terminator
    if (!currentBlockIsTerminated()) {
        builder.CreateBr(mergeBlock);
    }        

    // control of the IR generation is then returned to the main loop
    builder.SetInsertPoint(mergeBlock);
    return returnValue;
}
