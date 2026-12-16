// This header declares the one function this file makes public:
// generateLLVMIR(...).
#include "IRGenerator.hpp"

// AST.hpp defines Program, Expression, Statement, and the different concrete
// node classes that the parser creates. The generator reads those nodes; it
// does not change or take ownership of them.
#include "AST.hpp"

// These LLVM headers provide the C++ classes used below. In broad terms:
//   BasicBlock / Function / Module describe the structure of a program.
//   Constants / IRBuilder create values and instructions inside that program.
//   LLVMContext owns LLVM's shared type/constant data.
//   Verifier checks the module before we print it.
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Verifier.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>
#include <llvm/Support/raw_ostream.h>

// Standard C++ headers used by this implementation:
//   stdexcept       reports a source-program error to main().
//   cstdint         names the fixed-width unsigned integer type used by LLVM.
//   memory          provides unique_ptr for owning the LLVM Module.
//   string          stores source names and generated IR text.
//   unordered_map   maps Lumen variable names to their generated LLVM values.
#include <stdexcept>
#include <cstdint>
#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <iterator>

namespace {

// An unnamed namespace means "these names are private to this .cpp file".
// Other files cannot accidentally depend on the implementation details here.
//
// CodeGenerator translates the already-parsed syntax tree into LLVM IR. It
// owns the LLVMContext, IRBuilder, and Module used during that translation.
// LLVM Value pointers below are non-owning references: the LLVMContext/Module
// own the actual objects, so those pointers must not outlive this generator.
class CodeGenerator {
public:
    // Generate one complete LLVM module and return it as ordinary text.
    //
    // The input is a Program (the AST root). The result is a std::string
    // containing LLVM's textual IR, which tools like llvm-as can read.
    std::string generate(const Program& program) {
        // A Module is LLVM's container for functions and global data. The
        // unique_ptr means this CodeGenerator is responsible for deleting it.
        // Passing context connects the module to the types/constants it uses.
        module = std::make_unique<llvm::Module>("lumen", context);
        module->setTargetTriple(
            llvm::Triple(llvm::sys::getDefaultTargetTriple())
        );

        // Declare every function first so calls can refer forward or recurse.
        for (const auto& statement : program.statements) {
            if (const auto* definition =
                    dynamic_cast<const FunctionDecStatement*>(statement.get())) {
                declareFunction(*definition);
            }
        }
        for (const auto& statement : program.statements) {
            if (const auto* definition =
                    dynamic_cast<const FunctionDecStatement*>(statement.get())) {
                generateFunctionBody(*definition);
            }
        }

        // Top-level statements still run in main, whether or not the file
        // also contains user-defined functions.
        //
        // LLVM's i32 is a 32-bit integer. Returning i32 from main follows the
        // common C/C++ convention: zero means success; nonzero is an exit code.
        // The false argument says this function does not accept "...", unlike
        // printf, which is a variadic function.
        llvm::FunctionType* mainType =
            llvm::FunctionType::get(builder.getInt32Ty(), false);
        // Create the function itself. ExternalLinkage makes it visible to the
        // linker under the name "main". The final argument says which Module
        // should own the new Function.
        llvm::Function* mainFunction = llvm::Function::Create(
            mainType,
            llvm::Function::ExternalLinkage,
            "main",
            *module
        );

        // A BasicBlock is a sequence of instructions with one entry point.
        // All statements in this first backend go into one block named entry.
        llvm::BasicBlock* entry =
            llvm::BasicBlock::Create(context, "entry", mainFunction);

        // IRBuilder remembers where new instructions should be inserted.
        // From here on, builder.Create... calls add IR to the entry block.
        builder.SetInsertPoint(entry);

        // program.statements is a vector of owning unique_ptrs. "const auto&"
        // reads each pointer without copying it; *statement accesses the
        // Statement object the pointer owns.
        for (const auto& statement : program.statements) {
            if (dynamic_cast<const FunctionDecStatement*>(statement.get())) {
                continue;
            }
            // An `exit(...)` statement emits "ret", LLVM's return instruction.
            // A return ends the block (it is called a terminator), so later
            // statements cannot run and LLVM forbids appending more afterward.
            if (currentBlockIsTerminated()) {
                break;
            }

            // Translate one AST statement into zero or more LLVM instructions.
            generateStatement(*statement);
        }

        // If the source did not contain exit(...), give main a default return
        // value of 0. A function must end with a terminator such as "ret".
        if (!currentBlockIsTerminated()) {
            builder.CreateRet(builder.getInt32(0));
        }

        // Ask LLVM to check our work. The verifier returns true if it finds an
        // error and writes a human-readable explanation into this stream.
        std::string verificationMessage;
        llvm::raw_string_ostream verificationStream(verificationMessage);
        if (llvm::verifyModule(*module, &verificationStream)) {
            // Flush makes sure the stream's buffered text is in the string
            // before we include that text in the exception message.
            verificationStream.flush();
            throw std::runtime_error(
                "LLVM rejected the generated module:\n" + verificationMessage
            );
        }

        // LLVM prints into an output stream. raw_string_ostream is an LLVM
        // stream that appends to a normal std::string.
        std::string ir;
        llvm::raw_string_ostream irStream(ir);
        module->print(irStream, nullptr);
        irStream.flush();

        // Return a copy of the complete textual IR. The local stream and
        // module can now be destroyed safely; the caller only receives text.
        return ir;
    }

private:
    // LLVMContext owns LLVM's types and constants. LLVM uses one context so
    // types such as i32 are shared instead of recreated for every instruction.
    llvm::LLVMContext context;

    // The builder is the convenience API used to append instructions. Its
    // constructor receives the context whose types/values it will work with.
    llvm::IRBuilder<> builder{context};

    // unique_ptr expresses ownership: this class creates and destroys Module.
    // The pointer is empty until generate() creates the module.
    std::unique_ptr<llvm::Module> module;

    // This map is Lumen's compile-time symbol table: it answers "what LLVM
    // value represents the variable named x?". The std::string is the source
    // name; llvm::AllocaInst* points to a stored value in the module.
    //
    std::unordered_map<std::string, llvm::AllocaInst*> variables;

    // Check whether the current block has finished with a return or another
    // terminator. In this LLVM version getTerminator() asserts if a block is
    // unfinished, so inspect its last instruction only when one exists.
    bool currentBlockIsTerminated() const {
        const llvm::BasicBlock* block = builder.GetInsertBlock();
        return !block->empty() && block->back().isTerminator();
    }

    // Get (or add) the declaration for the C library's printf function.
    // This is used to implement Lumen's print(...) statement in this starter
    // backend, rather than implementing a runtime of our own.
    llvm::FunctionCallee getPrintf() {
        // printf's C signature is conceptually:
        //     int printf(const char* format, ...);
        // "..." means it can receive additional arguments, so the final true
        // below marks the LLVM function type as variadic.
        //
        // LLVM 23 uses opaque pointers: builder.getPtrTy() is LLVM's generic
        // pointer type (the old "i8*" spelling is no longer needed here).
        llvm::FunctionType* printfType = llvm::FunctionType::get(
            builder.getInt32Ty(),
            {builder.getPtrTy()},
            true
        );

        // The Module owns function declarations. If printf is already in the
        // module, reuse it; otherwise add a declaration with this type.
        return module->getOrInsertFunction("printf", printfType);
    }

    // Turn text into a pointer suitable for printf or an LLVM string value.
    llvm::Value* createStringPointer(const std::string& value, const llvm::Twine& name) {
        // LLVM keeps string bytes in a global array. For example, "hi" needs
        // [3 x i8]: 'h', 'i', and the terminating zero byte '\0'.
        //
        // CreateGlobalString adds that array to the Module. Its return value
        // points to the whole array, but printf expects a pointer to the first
        // character, so the GEP below computes that address.
        llvm::GlobalVariable* global =
            builder.CreateGlobalString(value, name);

        // GEP means "get element pointer". The first zero selects the array
        // itself; the second zero selects element 0 (the first character).
        // LLVM's opaque pointer type hides the old explicit i8* type.
        return builder.CreateInBoundsGEP(
            global->getValueType(),
            global,
            {builder.getInt32(0), builder.getInt32(0)},
            name + "ptr"
        );
    }

    // Convert one AST expression into an LLVM value.
    // Generates the LLVM IR code for a expression
    //
    // Every branch below recognizes one kind of AST node. dynamic_cast asks
    // whether the base-class reference really refers to that derived class;
    // the cast returns nullptr if it does not. This is how the generator
    // distinguishes, for example, an IntegerLiteral from a BinaryExpression.
    llvm::Value* generateExpression(const Expression& expression) {
        if (dynamic_cast<const InputExpression*>(&expression)) {
            return generateInputExpression();
        }

        if (const auto* call =
                dynamic_cast<const FunctionCallExpression*>(&expression)) {
            llvm::Function* function = module->getFunction(call->functionName);
            if (!function) {
                throw std::runtime_error(
                    "unknown function '" + call->functionName + "'"
                );
            }
            if (call->arguments.size() != function->arg_size()) {
                throw std::runtime_error(
                    "wrong number of arguments for function '" + call->functionName + "'"
                );
            }
            std::vector<llvm::Value*> arguments;
            for (std::size_t i = 0; i < call->arguments.size(); ++i) {
                llvm::Value* argument = generateExpression(*call->arguments[i]);
                auto parameter = function->arg_begin();
                std::advance(parameter, static_cast<std::ptrdiff_t>(i));
                if (argument->getType() != parameter->getType()) {
                    throw std::runtime_error(
                        "argument type mismatch in call to '" + call->functionName + "'"
                    );
                }
                arguments.push_back(argument);
            }
            return builder.CreateCall(function, arguments, "calltmp");
        }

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

        if (const auto* u64 =
                dynamic_cast<const u64Literal*>(&expression)) {
            return llvm::ConstantInt::get(
                builder.getInt64Ty(),
                static_cast<std::uint64_t>(u64->value),
                true
            );
        }
        if (const auto* u32 =
                dynamic_cast<const u32Literal*>(&expression)) {
            return llvm::ConstantInt::get(
                builder.getInt32Ty(),
                static_cast<std::uint32_t>(u32->value),
                true
            );
        }
        if (const auto* u16 =
                dynamic_cast<const u16Literal*>(&expression)) {
            return llvm::ConstantInt::get(
                builder.getInt16Ty(),
                static_cast<std::uint16_t>(u16->value),
                true
            );
        }
        if (const auto* u8 =
                dynamic_cast<const u8Literal*>(&expression)) {
            return llvm::ConstantInt::get(
                builder.getInt8Ty(),
                static_cast<std::uint8_t>(u8->value),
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

        if (const auto* print =
                dynamic_cast<const PrintExpression*>(&expression)) {
            return generatePrint(*print->expression);
        }

        if (const auto* typeof =
                dynamic_cast<const TypeOfExpression*>(&expression)) {
            return generateTypeOf(*typeof->expression);
        }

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

        if (const auto* unary =
                dynamic_cast<const UnaryExpression*>(&expression)) {
            // A unary expression has one child, such as the "5" in "-5".
            // Generate that child first so operand is an LLVM Value.
            llvm::Value* operand = generateExpression(*unary->operand);

            // The parser currently only creates unary minus. Keep this check
            // explicit so new unary operators cannot silently get wrong IR.
            if (!(unary->op == TokenType::Minus || unary->op == TokenType::Not)) {
                throw std::runtime_error("unsupported unary operator");
            }
            if (unary->op == TokenType::Minus) {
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
            } else if (unary->op == TokenType::Not) {
                if (operand->getType()->isIntegerTy(1)) {
                    return builder.CreateNot(operand, "notTmp");
                }
                throw std::runtime_error("unary 'not' operator requires a Bool");

            }
        }

        if (const auto* binary =
                dynamic_cast<const BinaryExpression*>(&expression)) {
            // A binary expression has two children and an operator, e.g.
            // left=2, op=Plus, right=3 for "2 + 3".
            return generateBinaryExpression(*binary);
        }

        // If we add a new AST expression class later, this makes the missing
        // implementation visible instead of producing invalid or empty IR.
        throw std::runtime_error("unsupported expression in LLVM IR generator");
    }

    // Generate arithmetic for a node such as "left + right".
    llvm::Value* generateBinaryExpression(const BinaryExpression& expression) {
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

            // If either side is floating-point, do the whole operation as double.
            // This lets expressions such as 2 + 3.5 work without an explicit cast.
            const bool useFloatingPoint = leftIsFloat || rightIsFloat;
            if (useFloatingPoint) {
                // SIToFP means "signed integer to floating point". Convert only
                // the integer side; the floating-point side is already a double.
                if (!leftIsFloat) {
                    left = builder.CreateSIToFP(left, builder.getDoubleTy(), "inttofp");
                }
                if (!rightIsFloat) {
                    right = builder.CreateSIToFP(right, builder.getDoubleTy(), "inttofp");
                }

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
                default:
                    // As above, fail clearly for any operator not implemented.
                    throw std::runtime_error("unsupported binary operator");
            }
        }
    }

    // Convert a top-level AST statement into LLVM instructions. Statements
    // that produce a runtime value return its LLVM Value; others return null.
    llvm::Value* generateStatement(const Statement& statement) {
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

    // Implement Lumen's print(expression) by calling the C printf function.
    // There's no LLVM support for signed vs unsigned, so all formatting strings use the signed version, even for unsigned values.
    llvm::Value* generatePrint(const Expression& expression) {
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
    
    llvm::Value* generateInputExpression() {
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
/*
Here are all the details needed for a function and that a FunctionDecStatement holds:
    std::string functionName;
    std::vector<Token> paramNames;
    std::vector<Token> paramTypes;
    std::string functionType;

*/
    llvm::Type* getFunctionType(const std::string& name) {
        if (name == "i8") return builder.getInt8Ty();
        if (name == "i16") return builder.getInt16Ty();
        if (name == "i32") return builder.getInt32Ty();
        if (name == "i64") return builder.getInt64Ty();
        if (name == "u8") return builder.getInt8Ty();
        if (name == "u16") return builder.getInt16Ty();
        if (name == "u32") return builder.getInt32Ty();
        if (name == "u64") return builder.getInt64Ty();
        if (name == "float") return builder.getDoubleTy();
        if (name == "string") return builder.getPtrTy();
        if (name == "bool") return builder.getInt1Ty();
        throw std::runtime_error("unsupported function type '" + name + "'");
    }

    llvm::Function* declareFunction(const FunctionDecStatement& definition) {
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

    void generateFunctionBody(const FunctionDecStatement& definition) {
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

    // Return a string describing the LLVM type produced by an expression.
    llvm::Value* generateTypeOf(const Expression& expression) {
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

    llvm::Value* generateIf(const IfStatement* definition) {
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

    llvm::Value* generateIfElse(const IfElseStatement* definition) {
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

};


} // namespace

// Public wrapper called by main.cpp. Keeping CodeGenerator private means
// callers only need to know about Program and the returned std::string.
std::string generateLLVMIR(const Program& program) {
    // The generator owns the LLVMContext. Create it here so every LLVM pointer
    // remains valid until generate() has printed all IR into a std::string.
    CodeGenerator generator;
    return generator.generate(program);
}
