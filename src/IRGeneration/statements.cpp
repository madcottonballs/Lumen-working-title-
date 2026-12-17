#include "IRGeneratorInternal.hpp"

// Convert a top-level AST statement into LLVM instructions. Statements
// that produce a runtime value return its LLVM Value; others return null.
llvm::Value* lumen::detail::CodeGenerator::generateStatement(const Statement& statement) {
    // variable assignment
    if (const auto* declaration =
            dynamic_cast<const VariableDeclaration*>(&statement)) {
        // A repeated declaration would make it unclear which value a
        // later use of the name should mean. There are no nested scopes
        // yet, so all names share this one map.
        if (variables.find(declaration->name) != variables.end()) {
            throw std::runtime_error(
                "variable '" + declaration->name + "' is already declared"
            );
        }

        // Generate the initializer first, then remember its Value under
        // the variable name. emplace adds one key/value pair to the map.
        // For "let x = 1 + 2", the map stores the result of that addition.
        llvm::Value* initialValue =
            generateExpression(*declaration->initializer);
        llvm::AllocaInst* slot =
            builder.CreateAlloca(initialValue->getType(), nullptr, declaration->name);
        builder.CreateStore(initialValue, slot);
        variables.emplace(declaration->name, slot);
        return nullptr;
    }
    // variable reassignment
    if (const auto* reassignment =
            dynamic_cast<const VariableReassignment*>(&statement)) { // reassignment is an instance of the VariableReassignment class


        auto locationOfVarNameInHash = variables.find(reassignment->name);
        if (locationOfVarNameInHash == variables.end()) {
            throw std::runtime_error(
                "variable '" + reassignment->name + "' was attempted to be reassigned, but was not declared"
            );
        }

        llvm::Value* newValue =
            generateExpression(*reassignment->newValue);
        llvm::AllocaInst* slot = locationOfVarNameInHash->second;
        if (newValue->getType() != slot->getAllocatedType()) {
            throw std::runtime_error(
                "cannot assign a value of a different type to variable '" +
                reassignment->name + "'"
            );
        }
        builder.CreateStore(newValue, slot);
        return nullptr;
    }


    if (const auto* print = dynamic_cast<const PrintStatement*>(&statement)) {
        // Keep the print-specific details in a helper so statement
        // dispatch stays easy to scan.
        return generatePrint(*print->expression);
    }

    if (const auto* returnStatement =
            dynamic_cast<const ReturnStatement*>(&statement)) {
        if (!builder.GetInsertBlock()->getParent() || builder.GetInsertBlock()->getParent()->getName() == "main") { // if parent function does not exist or is main
            throw std::runtime_error("return can only be used inside a function");
        }
        llvm::Value* value = generateExpression(*returnStatement->expression);
        if (value->getType() != builder.GetInsertBlock()->getParent()->getReturnType()) {
            throw std::runtime_error("function return type does not match its declared type");
        }
        builder.CreateRet(value);
        return value;
    }

    if (const auto* nopStatement = dynamic_cast<const NopStatement*>(&statement)) {
        return nullptr;
    }



    if (const auto* exit = dynamic_cast<const ExitStatement*>(&statement)) {
        if (builder.GetInsertBlock()->getParent()->getName() != "main") {
            throw std::runtime_error("exit(...) can only be used at the top level");
        }
        // exit(...) is implemented as returning from generated main().
        llvm::Value* result = generateExpression(*exit->expression);
        if (!result->getType()->isIntegerTy()) {
            throw std::runtime_error("exit(...) requires an integer value");
        }

        // The generated main returns i32, but Lumen integer expressions
        // are i64. CreateIntCast emits an instruction to convert the
        // expression to 32 bits; true requests a signed conversion.
        result = builder.CreateIntCast(
            result,
            builder.getInt32Ty(),
            true,
            "exitcode"
        );

        // CreateRet appends LLVM's "ret i32 ..." instruction. That ends
        // this block, so generate() ignores any later source statements.
        builder.CreateRet(result);
        return result;
    }

    if (const auto* ifStatement = dynamic_cast<const IfStatement*>(&statement)) {
        return generateIf(ifStatement);
    }

    if (const auto* ifElseStatement = dynamic_cast<const IfElseStatement*>(&statement)) {
        return generateIfElse(ifElseStatement);
    }

    if (const auto* whileStatement = dynamic_cast<const WhileStatement*>(&statement)) {
        return generateWhile(whileStatement);
    }

    if (const auto* expression =
            dynamic_cast<const ExpressionStatement*>(&statement)) {
            // A standalone expression like "2 + 3;" has no visible result.
            // Still generate it so invalid variable use is caught consistently
            // and the expression's instructions are represented in the IR.
        return generateExpression(*expression->expression);
    }

    // Just like expression handling, this prevents newly added statement
    // kinds from being accidentally ignored.
    throw std::runtime_error("unsupported statement in LLVM IR generator");
}
