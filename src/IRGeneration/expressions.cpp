#include "IRGeneratorInternal.hpp"

    // Convert one AST expression into an LLVM value.
    // Generates the LLVM IR code for a expression
    //
    // Every branch below recognizes one kind of AST node. dynamic_cast asks
    // whether the base-class reference really refers to that derived class;
    // the cast returns nullptr if it does not. This is how the generator
    // distinguishes, for example, an IntegerLiteral from a BinaryExpression.
llvm::Value* rabil::detail::CodeGenerator::generateExpression(const Expression& expression) {

        // ================================== TYPE GENERATION (converts a literal to llvm::Value*) ==================================
        if (const auto* i64 =
                dynamic_cast<const i64Literal*>(&expression)) {
            // Make an LLVM constant from the AST's int64_t value. getInt64Ty()
            // means a 64-bit integer (written "i64" in IR). LLVM integer
            // types are technically signless; later instructions such as
            // signed division choose how to interpret those bits.
            //
            // static_cast converts the C++ value to the unsigned parameter
            // type expected by ConstantInt::get. The final true asks LLVM to
            // sign-extend the value if a wider integer type is requested. At
            // i64 width, the same 64 bits as the AST's int64_t are preserved.
            return llvm::ConstantInt::get(
                builder.getInt64Ty(),
                static_cast<std::uint64_t>(i64->value),
                true
            );
        }
        if (const auto* i32 =
                dynamic_cast<const i32Literal*>(&expression)) {
            return llvm::ConstantInt::get(
                builder.getInt32Ty(),
                static_cast<std::uint32_t>(i32->value),
                true
            );
        }
        if (const auto* i16 =
                dynamic_cast<const i16Literal*>(&expression)) {
            return llvm::ConstantInt::get(
                builder.getInt16Ty(),
                static_cast<std::uint16_t>(i16->value),
                true
            );
        }
        if (const auto* i8 =
                dynamic_cast<const i8Literal*>(&expression)) {
            return llvm::ConstantInt::get(
                builder.getInt8Ty(),
                static_cast<std::uint8_t>(i8->value),
                true
            );
        }
        if (const auto* Bool =
                dynamic_cast<const BoolLiteral*>(&expression)) {
            return llvm::ConstantInt::get(
                builder.getInt1Ty(),
                static_cast<bool>(Bool->value),
                true
            );
        }

        if (const auto* floating =
                dynamic_cast<const FloatLiteral*>(&expression)) {
            // LLVM's double is a 64-bit floating-point type. Here we turn the
            // C++ double stored in the AST into an LLVM constant double.
            return llvm::ConstantFP::get(
                builder.getDoubleTy(),
                floating->value
            );
        }

        if (const auto* string =
                dynamic_cast<const StringLiteral*>(&expression)) {
            // A string is stored once as a global byte array in the Module.
            // Return a pointer to its first character so other IR can use it.
            return createStringPointer(string->value, "string");
        }

        // ================================== Keywords in an expression ==================================
        if (const auto* print =
                dynamic_cast<const PrintExpression*>(&expression)) {
            return generatePrint(*print->expression);
        }

        if (const auto* typeof =
                dynamic_cast<const TypeOfExpression*>(&expression)) {
            return generateTypeOf(*typeof->expression);
        }

        if (dynamic_cast<const InputExpression*>(&expression)) {
            return generateInputExpression();
        }

        if (const auto* call =
                dynamic_cast<const FunctionCallExpression*>(&expression)) {
            return generateCallExpression(*call);
        }

        // ================================== VARIABLES ==================================
        if (const auto* variable =
                dynamic_cast<const VariableExpression*>(&expression)) {
            // Look up a variable that was recorded when its let declaration
            // was generated. find() returns an iterator; end() means "not
            // present". This catches typos/use-before-declaration early.
            const auto found = variables.find(variable->name);
            if (found == variables.end()) {
                throw std::runtime_error(
                    "use of undeclared variable '" + variable->name + "'"
                );
            }

            return builder.CreateLoad(
                found->second->getAllocatedType(),
                found->second,
                variable->name
            );
        }

        // ================================== EXPRESSIONS WITH SUB-NODES ==================================
        if (const auto* unary =
                dynamic_cast<const UnaryExpression*>(&expression)) {
            return generateUnaryExpression(*unary);
        }

        if (const auto* binary =
                dynamic_cast<const BinaryExpression*>(&expression)) {
            // A binary expression has two children and an operator, e.g.
            // left=2, op=Plus, right=3 for "2 + 3".
            return generateBinaryExpression(*binary);
        }

        if (const auto* arrow =
                dynamic_cast<const ArrowExpression*>(&expression)) {
            return generateArrowExpression(*arrow);
        }

        // If we add a new AST expression class later, this makes the missing
        // implementation visible instead of producing invalid or empty IR.
        throw std::runtime_error("unsupported expression in LLVM IR generator");
    }

llvm::Value* rabil::detail::CodeGenerator::generateArrowExpression(const ArrowExpression& definition) {
    llvm::Value* lhs = generateExpression(*(definition.expression));
    llvm::Value* converted;

    if (lhs->getType()->isIntegerTy()) { // handles the conversions if the lhs is an int
        if (definition.destType == "i8") { // int -> i8
            converted = builder.CreateIntCast(
            lhs,              // integer value to convert
            builder.getInt8Ty(), // destination type
            true,               // signed conversion
            "casttmp"            // optional name for the generated instruction
            );
        } else if (definition.destType == "i16") { // int -> i16
            converted = builder.CreateIntCast(
            lhs,              // integer value to convert
            builder.getInt16Ty(), // destination type
            true,               // signed conversion
            "casttmp"            // optional name for the generated instruction
            );
        } else if (definition.destType == "i32") { // int -> i32
            converted = builder.CreateIntCast(
            lhs,              // integer value to convert
            builder.getInt32Ty(), // destination type
            true,               // signed conversion
            "casttmp"            // optional name for the generated instruction
            );
        } else if (definition.destType == "i64") { // int -> i64
            converted = builder.CreateIntCast(
            lhs,              // integer value to convert
            builder.getInt64Ty(), // destination type
            true,               // signed conversion
            "casttmp"            // optional name for the generated instruction
            );
        } else if (definition.destType == "float") { // int -> float
            converted = builder.CreateSIToFP(lhs, builder.getDoubleTy());
        } else if (definition.destType == "bool") { // int -> bool
            // because there is no direct conversion natively, it essentially runs "lhs != 0"
            converted = builder.CreateICmpNE(lhs, llvm::ConstantInt::get(lhs->getType(), 0));
        }
    } else if (lhs->getType()->isFloatingPointTy()) { // handles the conversions if the lhs is a float
        if (definition.destType == "i8") { // float -> i8
            converted = builder.CreateFPToSI(lhs, builder.getInt8Ty());
        } else if (definition.destType == "i16") { // float -> i16
            converted = builder.CreateFPToSI(lhs, builder.getInt16Ty());
        } else if (definition.destType == "i32") { // float -> i32
            converted = builder.CreateFPToSI(lhs, builder.getInt32Ty());
        } else if (definition.destType == "i64") { // float -> i64
            converted = builder.CreateFPToSI(lhs, builder.getInt64Ty());
        } else if (definition.destType == "float") { // float -> float
            converted = lhs;
        } else if (definition.destType == "bool") { // float -> bool
            // because there is no direct conversion natively, it essentially runs "lhs != 0.0"
            converted = builder.CreateFCmpONE(lhs, llvm::ConstantFP::get(lhs->getType(), 0.0));
        }
    } else if (lhs->getType()->isIntegerTy(1)) { // handles the conversions if the lhs is a bool
        if (definition.destType == "i8") { // bool -> i8
            converted = builder.CreateIntCast(lhs, builder.getInt1Ty(), true, "casttmp");
        } else if (definition.destType == "i16") { // bool -> i16
            converted = builder.CreateIntCast(lhs, builder.getInt1Ty(), true, "casttmp");
        } else if (definition.destType == "i32") { // bool -> i32
            converted = builder.CreateIntCast(lhs, builder.getInt1Ty(), true, "casttmp");
        } else if (definition.destType == "i64") { // bool -> i64
            converted = builder.CreateIntCast(lhs, builder.getInt1Ty(), true, "casttmp");
        } else if (definition.destType == "float") { // bool -> float
            converted = builder.CreateSIToFP(lhs, builder.getDoubleTy());
        } else if (definition.destType == "bool") { // bool -> bool
            converted = lhs;
        }
    }

    return converted;
}

llvm::Value* rabil::detail::CodeGenerator::generateCallExpression(const FunctionCallExpression& call) {
    llvm::Function* function = module->getFunction(call.functionName);
    if (!function) {
        throw std::runtime_error(
            "unknown function '" + call.functionName + "'"
        );
    }
    if (call.arguments.size() != function->arg_size()) {
        throw std::runtime_error(
            "wrong number of arguments for function '" + call.functionName + "'"
        );
    }
    std::vector<llvm::Value*> arguments;
    for (std::size_t i = 0; i < call.arguments.size(); ++i) {
        llvm::Value* argument = generateExpression(*call.arguments[i]);
        auto parameter = function->arg_begin();
        std::advance(parameter, static_cast<std::ptrdiff_t>(i));
        if (argument->getType() != parameter->getType()) {
            throw std::runtime_error(
                "argument type mismatch in call to '" + call.functionName + "'"
            );
        }
        arguments.push_back(argument);
    }
    return builder.CreateCall(function, arguments, "calltmp");

}   

llvm::Value* rabil::detail::CodeGenerator::generateUnaryExpression(const UnaryExpression& unary) {
    // A unary expression has one child, such as the "5" in "-5".
    // Generate that child first so operand is an LLVM Value.
    llvm::Value* operand = generateExpression(*(unary.operand));

    // The parser currently only creates unary minus. Keep this check
    // explicit so new unary operators cannot silently get wrong IR.
    if (!(unary.op == TokenType::Minus || unary.op == TokenType::Not)) {
        throw std::runtime_error("unsupported unary operator");
    }
    if (unary.op == TokenType::Minus) {
        // Floating-point and integer negation use different LLVM
        // instructions. isFloatingPointTy()/isIntegerTy() inspect type.
        if (operand->getType()->isFloatingPointTy()) {
            return builder.CreateFNeg(operand, "negtmp");
        }
        if (operand->getType()->isIntegerTy()) {
            return builder.CreateNeg(operand, "negtmp");
        }

        // For example, a string cannot be negated.
        throw std::runtime_error("unary '-' requires a number");
    } else if (unary.op == TokenType::Not) {
        if (operand->getType()->isIntegerTy(1)) {
            return builder.CreateNot(operand, "notTmp");
        }
        throw std::runtime_error("unary 'not' operator requires a Bool");

    }

}

// Generate arithmetic for a node such as "left + right".
llvm::Value* rabil::detail::CodeGenerator::generateBinaryExpression(const BinaryExpression& expression) {
    // Recursion means each child can itself be a literal, variable, or
    // nested expression. For "2 + 3 * 4", the parser's AST already
    // preserves the correct order, and these calls generate its children.
    llvm::Value* left = generateExpression(*expression.left);
    llvm::Value* right = generateExpression(*expression.right);


    if (expression.op == TokenType::Equal) {
        bool sameType = left->getType() == right->getType();
        if (!sameType) {
            throw std::runtime_error("Cannot compare values of different types"); 
        }

        if (left->getType()->isIntegerTy()) {
            return builder.CreateICmpEQ(left, right, "intEqualityTmp");
        } else if (left->getType()->isFloatingPointTy()) {
            return builder.CreateFCmpOEQ(left, right, "floatEqualityTmp");
        } else {
            throw std::runtime_error("Tried to use a non-valid type in an equality operator. Valid types are all integer types, floats, and bools.");
        }
    
    } else if (expression.op == TokenType::NotEq) {
        bool sameType = left->getType() == right->getType();
        if (!sameType) {
            throw std::runtime_error("Cannot compare values of different types"); 
        }

        if (left->getType()->isIntegerTy()) {
            return builder.CreateICmpNE(left, right, "intInEqualityTmp");
        } else if (left->getType()->isFloatingPointTy()) {
            return builder.CreateFCmpONE(left, right, "floatInEqualityTmp");
        } else {
            throw std::runtime_error("Tried to use a non-valid type in an equality operator. Valid types are all integer types, floats, and bools.");
        }

    } else if (expression.op == TokenType::GtrOrEq) {
        bool sameType = left->getType() == right->getType();
        if (!sameType) {
            throw std::runtime_error("Cannot compare values of different types"); 
        }

        if (left->getType()->isIntegerTy()) {
            return builder.CreateICmpSGE(left, right, "intGtrOrEqTmp");
        } else if (left->getType()->isFloatingPointTy()) {
            return builder.CreateFCmpOGE(left, right, "floatGtrOrEqmp");
        } else {
            throw std::runtime_error("Tried to use a non-valid type in an equality operator. Valid types are all integer types, floats, and bools.");
        }

    } else if (expression.op == TokenType::LessOrEq) {
        bool sameType = left->getType() == right->getType();
        if (!sameType) {
            throw std::runtime_error("Cannot compare values of different types"); 
        }

        if (left->getType()->isIntegerTy()) {
            return builder.CreateICmpSLE(left, right, "intLessOrEqTmp");
        } else if (left->getType()->isFloatingPointTy()) {
            return builder.CreateFCmpOLE(left, right, "floatLessOrEqTmp");
        } else {
            throw std::runtime_error("Tried to use a non-valid type in an equality operator. Valid types are all integer types, floats, and bools.");
        }

    } else if (expression.op == TokenType::And) {
        bool sameType = left->getType()->isIntegerTy(1) && right->getType()->isIntegerTy(1);
        if (!sameType) {
            throw std::runtime_error("Cannot do logical and on values that aren't of type Bool"); 
        }

        return builder.CreateLogicalAnd(left, right, "andtmp");

    } else if (expression.op == TokenType::Or) {
        bool sameType = left->getType()->isIntegerTy(1) && right->getType()->isIntegerTy(1);
        if (!sameType) {
            throw std::runtime_error("Cannot do logical or on values that aren't of type Bool"); 
        }

        return builder.CreateLogicalOr(left, right, "andtmp");
    
    } else if (expression.op == TokenType::Greater) {
        bool sameType = left->getType() == right->getType();
        if (!sameType) {
            throw std::runtime_error("Cannot compare values of different types");
        }
        if (left->getType()->isIntegerTy()) {
            return builder.CreateICmpSGT(left, right, "intGreaterTmp");
        } else if (left->getType()->isFloatingPointTy()) {
            return builder.CreateFCmpOGT(left, right, "fltGreaterTmp");
        } else {
            throw std::runtime_error("Tried to use a non-valid type in an equality operator. Valid types are all integer types, floats, and bools.");
        }
        
    } else if (expression.op == TokenType::Less) {
        bool sameType = left->getType() == right->getType();
        if (!sameType) {
            throw std::runtime_error("Cannot compare values of different types");
        }
        if (left->getType()->isIntegerTy()) {
            return builder.CreateICmpSLT(left, right, "intLessTmp");
        } else if (left->getType()->isFloatingPointTy()) {
            return builder.CreateFCmpOLT(left, right, "fltLessTmp");
        } else {
            throw std::runtime_error("Tried to use a non-valid type in an equality operator. Valid types are all integer types, floats, and bools.");
        }

    } else {
        // Ask LLVM what type each generated value has. Arithmetic is only
        // supported for integer and floating-point values in this backend.
        const bool leftIsFloat = left->getType()->isFloatingPointTy();
        const bool rightIsFloat = right->getType()->isFloatingPointTy();

        // A pointer here would mean a string was used in arithmetic, e.g.
        // "hello" + 2. Report a useful language error instead of asking LLVM
        // to build an invalid add instruction.
        if ((!leftIsFloat && !left->getType()->isIntegerTy()) ||
            (!rightIsFloat && !right->getType()->isIntegerTy())) {
            throw std::runtime_error("arithmetic operators require numbers");
        }

        const bool useFloatingPoint = leftIsFloat && rightIsFloat;
        if (leftIsFloat != rightIsFloat) {
            throw std::runtime_error("Either the lhs or rhs of a arithmatic operation is a float where an integer is expected.");
        }
        if (useFloatingPoint) {

            // LLVM has separate arithmetic instructions for doubles. "F" in
            // FAdd/FSub/FMul/FDiv means floating point. The final string is a
            // temporary name to make the printed IR easier for a human to read.
            switch (expression.op) {
                case TokenType::Plus:
                    return builder.CreateFAdd(left, right, "addtmp");
                case TokenType::Minus:
                    return builder.CreateFSub(left, right, "subtmp");
                case TokenType::Star:
                    return builder.CreateFMul(left, right, "multmp");
                case TokenType::Slash:
                    return builder.CreateFDiv(left, right, "divtmp");
                case TokenType::Modulo:
                    return builder.CreateFRem(left, right, "remtmp");
                default:
                    // This should only happen if the parser gains a new
                    // binary operator without adding support here.
                    throw std::runtime_error("unsupported binary operator");
            }
        }

        // If neither operand was a float, both are integers. Integer
        // operations use the non-F LLVM instruction names.
        switch (expression.op) {
            case TokenType::Plus:
                return builder.CreateAdd(left, right, "addtmp"); // "addtmp" is the name of the llvm::Value storing the result. %addtmp = blah blah blah
            case TokenType::Minus:
                return builder.CreateSub(left, right, "subtmp");
            case TokenType::Star:
                return builder.CreateMul(left, right, "multmp");
            case TokenType::Slash:
                // Lumen integer literals are signed, so use signed division.
                return builder.CreateSDiv(left, right, "divtmp");
            case TokenType::Modulo:
                return builder.CreateSRem(left, right, "remtmp");
            default:
                // As above, fail clearly for any operator not implemented.
                throw std::runtime_error("unsupported binary operator");
        }
    }
}

// Implement Lumen's print(expression) by calling the C printf function.
// There's no LLVM support for signed vs unsigned, so all formatting strings use the signed version, even for unsigned values.
llvm::Value* rabil::detail::CodeGenerator::generatePrint(const Expression& expression) {
    // First generate the value that should be printed. Its LLVM type tells
    // us which printf format string we need.
    llvm::Value* value = generateExpression(expression);

    // This pointer will refer to a global format string such as "%lld\n".
    llvm::Value* format = nullptr;
    auto valueType = value->getType();

    if (valueType->isFloatingPointTy()) {
        format = createStringPointer("%g\n", "format"); // printf's %g displays a double using a compact decimal format.
    } else if (valueType->isIntegerTy(1)) { // boolean
        llvm::Value* trueText = createStringPointer("true", "booltrue");
        llvm::Value* falseText = createStringPointer("false", "boolfalse");

        value = builder.CreateSelect(value, trueText, falseText, "booltext");
        format = createStringPointer("%s\n", "format");        
    
    } else if (valueType->isIntegerTy(8)) { // i8/u8
        format = createStringPointer("%hhd\n", "format");
    
    } else if (valueType->isIntegerTy(16)) { // i16/u16
        format = createStringPointer("%hd\n", "format");
    
    } else if (valueType->isIntegerTy(32)) { // i32/u32
        format = createStringPointer("%d\n", "format");
    
    } else if (valueType->isIntegerTy(64)) { // i64/u64
        format = createStringPointer("%lld\n", "format");
    
    } else if (valueType->isPointerTy()) {
            // In this first version, pointers in an expression are strings.
            // %s tells printf to read characters until the '\0' terminator.
        format = createStringPointer("%s\n", "format");
    
    } else {
            // Do not guess a format for a type we do not yet support.
        throw std::runtime_error("print(...) cannot print this value type. Check generatePrint() in IRGenerator.cpp.");
    }

    // Add a call instruction: printf(format, value). The first argument is
    // always the format string; the second is the actual Lumen value.
    // Keeping them separate means '%' inside a printed string is safe.
    return builder.CreateCall(getPrintf(), {format, value}, "printresult");
}
    
llvm::Value* rabil::detail::CodeGenerator::generateInputExpression() {
    llvm::Type* ptrTy = builder.getPtrTy();

    auto fgetsFn = module->getOrInsertFunction(
        "fgets",
        llvm::FunctionType::get(
            ptrTy,
            {ptrTy, builder.getInt32Ty(), ptrTy},
            false
        )
    );

    constexpr unsigned capacity = 256;
    llvm::ArrayType* bufferType =
        llvm::ArrayType::get(builder.getInt8Ty(), capacity);

    llvm::Value* storage =
        builder.CreateAlloca(bufferType, nullptr, "input.storage");

    llvm::Value* buffer = builder.CreateInBoundsGEP(
        bufferType,
        storage,
        {builder.getInt32(0), builder.getInt32(0)},
        "input.buffer"
    );
    // If fgets sees EOF before reading anything, it leaves the buffer
    // untouched. Initialize it so the returned string is still empty.
    builder.CreateStore(builder.getInt8(0), buffer);

    // On Windows, stdin is exposed by the UCRT through this accessor.
    // Its index 0 is the standard input stream.
    llvm::FunctionCallee getStdin = module->getOrInsertFunction(
        "__acrt_iob_func",
        llvm::FunctionType::get(
            ptrTy,
            {builder.getInt32Ty()},
            false
        )
    );
    llvm::Value* stdinValue =
        builder.CreateCall(getStdin, {builder.getInt32(0)}, "stdin");

    builder.CreateCall(
        fgetsFn,
        {buffer, builder.getInt32(capacity), stdinValue},
        "input.result"
    );

    // strcspn returns the first index containing either carriage return
    // or newline, or the index of the string terminator if neither exists.
    llvm::Type* sizeType = builder.getIntNTy(
        static_cast<unsigned>(sizeof(std::size_t) * 8)
    );
    llvm::FunctionCallee findLineEnd = module->getOrInsertFunction(
        "strcspn",
        llvm::FunctionType::get(sizeType, {ptrTy, ptrTy}, false)
    );
    llvm::Value* lineEnd = builder.CreateCall(
        findLineEnd,
        {buffer, createStringPointer("\r\n", "input.linebreaks")},
        "input.length"
    );
    llvm::Value* terminator = builder.CreateInBoundsGEP(
        builder.getInt8Ty(), buffer, lineEnd, "input.terminator"
    );
    builder.CreateStore(builder.getInt8(0), terminator);

    return buffer;
}


    // Return a string describing the LLVM type produced by an expression.
llvm::Value* rabil::detail::CodeGenerator::generateTypeOf(const Expression& expression) {
    llvm::Type* type = generateExpression(expression)->getType();
    std::string typeName;
    if (type->isIntegerTy(1)) {
        typeName = "bool";
    } else if (type->isIntegerTy()) {
        typeName = "i" + std::to_string(type->getIntegerBitWidth());
    } else if (type->isFloatingPointTy()) {
        typeName = "float";
    } else if (type->isPointerTy()) {
        // Lumen currently uses pointers for strings in expressions.
        typeName = "string";
    } else {
        throw std::runtime_error(
            "typeOf(...) does not support this LLVM value type"
        );
    }

    return createStringPointer(typeName, "typeof"); // first arg is a std::string called "value", second arg is a llvm:Twine which will become the name of the llvm::Value
}

