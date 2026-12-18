#include "IRGeneratorInternal.hpp"

llvm::Function* rabil::detail::CodeGenerator::declareFunction(const FunctionDecStatement& definition) {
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

void rabil::detail::CodeGenerator::generateFunctionBody(const FunctionDecStatement& definition) {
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

llvm::Value* rabil::detail::CodeGenerator::generateIf(const IfStatement* definition) {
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

llvm::Value* rabil::detail::CodeGenerator::generateWhile(const WhileStatement* definition) {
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

llvm::Value* rabil::detail::CodeGenerator::generateUnCondLoop(const UnCondLoopStatement* definition) {
/*
========================== TARGET GENERATED IR ========================== 
Entry:
	Nop
    br label %Loop
Loop:
    Nop
    Nop 					; in one of these body instructions, there will
    Nop     				; be a break, branch to mergeLoop
    Nop
    Nop
    br label %Loop
mergeLoop:
	Nop
	nop

*/
    llvm::Function* currentFunction = builder.GetInsertBlock()->getParent();

    llvm::BasicBlock* bodyBlock = llvm::BasicBlock::Create(context, "unCondLoopBody", currentFunction);
    llvm::BasicBlock* mergeBlock = llvm::BasicBlock::Create(context, "unCondLoopMerge", currentFunction);

    builder.CreateBr(bodyBlock); // jump to body block

    // generate statements in body block
    builder.SetInsertPoint(bodyBlock);
    for (const auto& statement : definition->body) {
        if (currentBlockIsTerminated()) {
            break;
        }
        generateStatement(*statement);
    }

    llvm::Value* returnValue = builder.CreateBr(bodyBlock); // jump back to start of body block

    builder.SetInsertPoint(mergeBlock);

    return returnValue;
}

llvm::Value* rabil::detail::CodeGenerator::generateIterativeLoop(const IterativeLoopStatement* definition) {
/*
========================== TARGET GENERATED IR ========================== 
entry: 
    %i = alloca i32, align 4 
    store i32 0, ptr %i, align 4
    br label %Loop 
Loop:
    ; %i starts at 0 here
    ; ... Body (break -> br label %mergeLoop, continue -> br label %LoopLatch) ... 
    br label %LoopLatch
LoopLatch: 
    %iVal = load i32, ptr %i, align 4 
    %inc = add i32 %iVal, 1 
    store i32 %inc, ptr %i, align 4 
    br label %Loop
MergeLoop:
    nop
    nop

*/
    llvm::Function* currentFunction = builder.GetInsertBlock()->getParent();

    llvm::BasicBlock* bodyBlock = llvm::BasicBlock::Create(context, "iterativeLoopBody", currentFunction);
    llvm::BasicBlock* latchBlock = llvm::BasicBlock::Create(context, "iterativeLoopLatch", currentFunction);
    llvm::BasicBlock* mergeBlock = llvm::BasicBlock::Create(context, "iterativeLoopMerge", currentFunction);

    auto llvm_i32_type = llvm::Type::getInt32Ty(context);

    if (variables.find(definition->name) != variables.end()) { // checks if the variable name is already used
            throw std::runtime_error(
                "variable '" + definition->name + "' is already declared"
            );
        }

    llvm::Value* initialValue = builder.getInt32(0); // gets an i32 of value 0
    llvm::AllocaInst* slot = builder.CreateAlloca(llvm_i32_type, nullptr, definition->name);  // allocates the variable
    llvm::Value* returnValue = builder.CreateStore(initialValue, slot);                                                                    // loads 0 into variable
    variables.emplace(definition->name, slot);                                                                 // adds the variable to the variables

    builder.CreateBr(bodyBlock); // jump to start of body block

    // generate bodyblock
    builder.SetInsertPoint(bodyBlock);
    for (const auto& statement : definition->body) {
        if (currentBlockIsTerminated()) {
            break;
        }
        generateStatement(*statement);
    }
    builder.CreateBr(latchBlock);

    // generate latch block
    builder.SetInsertPoint(latchBlock);
    llvm::Value* valueOfVar = builder.CreateLoad(llvm_i32_type, slot, "valueOfIterator");
    llvm::Value* addResult = builder.CreateAdd(valueOfVar, builder.getInt32(1), "addtmp"); // add 1 to valueOfVar
    builder.CreateStore(addResult, slot); // store the add result back into the variable
    builder.CreateBr(bodyBlock);

    // generate merge block
    builder.SetInsertPoint(mergeBlock);
    variables.erase(definition->name); // erase generated variable

    return returnValue;
}

llvm::Value* rabil::detail::CodeGenerator::generateSpecifiedLoop(const SpecifiedLoopStatement* definition) {
/*
========================== TARGET GENERATED IR ========================== 

Entry:
	Nop
	nop
    %i = alloca i32, align 4 ; allocates space
    store i32 0, ptr %i, align 4
    br label %Loop
Loop:
    Nop
    Nop 					
    Nop
    Nop
    br label %LoopLatch
LoopLatch:
	%iVal = load i32, ptr %i, align 4	; load the value of i into iVal 
    %inc = add i32 %iVal, 1 		; add 1 to iVal
    store i32 %inc, ptr %i, align 4		; load incremented iVal back into i

    %res1 = icmp slt i32 %inc, 10 	; slt = signed less than
								
    br i1 %res1, label %Loop, label %mergeLoop	; Loop if true, mergeLoop not
mergeLoop:
	Nop
	nop

*/
    llvm::Function* currentFunction = builder.GetInsertBlock()->getParent();

    llvm::BasicBlock* bodyBlock = llvm::BasicBlock::Create(context, "specifiedLoopBody", currentFunction);
    llvm::BasicBlock* latchBlock = llvm::BasicBlock::Create(context, "specifiedLoopLatch", currentFunction);
    llvm::BasicBlock* mergeBlock = llvm::BasicBlock::Create(context, "specifiedLoopMerge", currentFunction);

    auto llvm_i32_type = llvm::Type::getInt32Ty(context);

    if (variables.find(definition->name) != variables.end()) { // checks if the variable name is already used
            throw std::runtime_error(
                "variable '" + definition->name + "' is already declared"
            );
        }

    // generate tail code for entry block
    llvm::Value* initialValue = builder.getInt32(0); // gets an i32 of value 0
    llvm::AllocaInst* slot = builder.CreateAlloca(llvm_i32_type, nullptr, definition->name);  // allocates the variable
    builder.CreateStore(initialValue, slot);          // loads 0 into variable
    variables.emplace(definition->name, slot);        // adds the variable to the variables for reference in the body block

    builder.CreateBr(bodyBlock); // jump to start of body block

    // generate bodyblock
    builder.SetInsertPoint(bodyBlock);
    for (const auto& statement : definition->body) {
        if (currentBlockIsTerminated()) {
            break;
        }
        generateStatement(*statement);
    }
    builder.CreateBr(latchBlock);

    // generate latch block
    builder.SetInsertPoint(latchBlock);
    llvm::Value* valueOfVar = builder.CreateLoad(llvm_i32_type, slot, "valueOfIterator");
    llvm::Value* addResult = builder.CreateAdd(valueOfVar, builder.getInt32(1), "addtmp"); // add 1 to valueOfVar
    builder.CreateStore(addResult, slot); // store the add result back into the variable

    llvm::Value* times = generateExpression(*(definition->times)); // find out how many times we're looping

    // we must convert addResult to an i64 if times is an i64, because ICmpSLT requires both int's to have the same bit width
    // we know addResult is always 32 bit because it is based off the compiler-generated iterator variable
    if (times->getType()->getIntegerBitWidth() == 64) {
        addResult = builder.CreateIntCast(addResult, builder.getInt64Ty(), true);
    }

    llvm::Value* conditional = builder.CreateICmpSLT(addResult, times, "intLessTmp"); // compare the new value of the var with the time's we're looping

    llvm::Value* returnValue = builder.CreateCondBr(conditional, bodyBlock, mergeBlock); // if conditional, jump to then block, else jump to merge block

    // generate merge block
    builder.SetInsertPoint(mergeBlock);
    variables.erase(definition->name); // erase generated variable

    return returnValue;
}

llvm::Value* rabil::detail::CodeGenerator::generateIfElse(const IfElseStatement* definition) {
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
