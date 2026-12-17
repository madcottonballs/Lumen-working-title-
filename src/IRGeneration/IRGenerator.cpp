#include "IRGenerator.hpp"
#include "IRGeneratorInternal.hpp"

#include <llvm/IR/Verifier.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>

#include <stdexcept>

namespace lumen::detail {

bool CodeGenerator::currentBlockIsTerminated() const {
    const llvm::BasicBlock* block = builder.GetInsertBlock();
    return !block->empty() && block->back().isTerminator();
}

llvm::FunctionCallee CodeGenerator::getPrintf() {
    llvm::FunctionType* printfType = llvm::FunctionType::get(
        builder.getInt32Ty(),
        {builder.getPtrTy()},
        true
    );
    return module->getOrInsertFunction("printf", printfType);
}

llvm::Value* CodeGenerator::createStringPointer(
    const std::string& value,
    const llvm::Twine& name
) {
    llvm::GlobalVariable* global = builder.CreateGlobalString(value, name);
    return builder.CreateInBoundsGEP(
        global->getValueType(),
        global,
        {builder.getInt32(0), builder.getInt32(0)},
        name + "ptr"
    );
}

llvm::Type* CodeGenerator::getFunctionType(const std::string& name) {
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

std::string CodeGenerator::generate(const Program& program) {
    module = std::make_unique<llvm::Module>("lumen", context);
    module->setTargetTriple(
        llvm::Triple(llvm::sys::getDefaultTargetTriple())
    );

    // Declare functions first so forward calls and recursion can resolve.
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

    // Top-level statements execute in the generated process entry point.
    llvm::FunctionType* mainType =
        llvm::FunctionType::get(builder.getInt32Ty(), false);
    llvm::Function* mainFunction = llvm::Function::Create(
        mainType,
        llvm::Function::ExternalLinkage,
        "main",
        *module
    );
    llvm::BasicBlock* entry =
        llvm::BasicBlock::Create(context, "entry", mainFunction);
    builder.SetInsertPoint(entry);

    for (const auto& statement : program.statements) {
        if (dynamic_cast<const FunctionDecStatement*>(statement.get())) {
            continue;
        }
        if (currentBlockIsTerminated()) {
            break;
        }
        generateStatement(*statement);
    }

    if (!currentBlockIsTerminated()) {
        builder.CreateRet(builder.getInt32(0));
    }

    std::string verificationMessage;
    llvm::raw_string_ostream verificationStream(verificationMessage);
    if (llvm::verifyModule(*module, &verificationStream)) {
        verificationStream.flush();
        throw std::runtime_error(
            "LLVM rejected the generated module:\n" + verificationMessage
        );
    }

    std::string ir;
    llvm::raw_string_ostream irStream(ir);
    module->print(irStream, nullptr);
    irStream.flush();
    return ir;
}

} // namespace lumen::detail

std::string generateLLVMIR(const Program& program) {
    lumen::detail::CodeGenerator generator;
    return generator.generate(program);
}
