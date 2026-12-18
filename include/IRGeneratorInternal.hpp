#pragma once

#include "AST.hpp"

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/Support/raw_ostream.h>

#include <memory>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace rabil::detail {

class CodeGenerator {
public:
    std::string generate(const Program& program);

private:
    llvm::LLVMContext context;
    llvm::IRBuilder<> builder{context};
    std::unique_ptr<llvm::Module> module;
    std::unordered_map<std::string, llvm::AllocaInst*> variables;

    bool currentBlockIsTerminated() const;
    llvm::FunctionCallee getPrintf();
    llvm::Value* createStringPointer(
        const std::string& value,
        const llvm::Twine& name
    );

    llvm::Value* generateExpression(const Expression& expression);
    llvm::Value* generateCallExpression(const FunctionCallExpression& call);
    llvm::Value* generateUnaryExpression(const UnaryExpression& unary);
    llvm::Value* generateBinaryExpression(const BinaryExpression& expression);
    llvm::Value* generatePrint(const Expression& expression);
    llvm::Value* generateInputExpression();
    llvm::Value* generateTypeOf(const Expression& expression);
    llvm::Value* generateArrowExpression(const ArrowExpression& definition);
    
    llvm::Function* declareFunction(const FunctionDecStatement& definition);
    void generateFunctionBody(const FunctionDecStatement& definition);
    llvm::Value* generateStatement(const Statement& statement);
    llvm::Value* generateIf(const IfStatement* definition);
    llvm::Value* generateIfElse(const IfElseStatement* definition);
    llvm::Value* generateWhile(const WhileStatement* definition);
    llvm::Value* generateUnCondLoop(const UnCondLoopStatement* definition);
    llvm::Value* generateIterativeLoop(const IterativeLoopStatement* definition);
    llvm::Value* generateSpecifiedLoop(const SpecifiedLoopStatement* definition);

    llvm::Type* getFunctionType(const std::string& name);
    
    llvm::Value* generateCompound(
        const std::string& variableName,
        const Expression& rhsExpression,
        std::string operation
    );
};

} // namespace rabil::detail
