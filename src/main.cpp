
#include <iostream>
#include <vector>
#include <string>

#include <fstream>
#include <filesystem>
#include <sstream>
#include <cstdlib>
#include <exception>
#include <chrono>
#include <optional>
#include <vector>

#ifdef _WIN32
#include <process.h>
#endif

// The compiler pipeline runs in this order:
// source text -> tokens -> AST (Program) -> LLVM IR text.
#include "Lexer.hpp"
#include "Token.hpp"
#include "Parser.hpp"
#include "IRGenerator.hpp"

// Converts token types into readable names.
std::string tokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::i8: return "i8";
        case TokenType::i16: return "i16";
        case TokenType::i32: return "i32";
        case TokenType::i64: return "i64";
        case TokenType::u8: return "u16";
        case TokenType::u16: return "u16";
        case TokenType::u32: return "u32";
        case TokenType::u64: return "u64";
        case TokenType::Identifier: return "Identifier";
        case TokenType::String: return "String";
        case TokenType::Let: return "Let";
        case TokenType::Print: return "Print";
        case TokenType::Exit: return "Exit";
        case TokenType::Plus: return "Plus";
        case TokenType::Minus: return "Minus";
        case TokenType::Star: return "Star";
        case TokenType::Slash: return "Slash";
        case TokenType::Equal: return "Equal";
        case TokenType::Semicolon: return "Semicolon";
        case TokenType::LeftParen: return "LeftParen";
        case TokenType::RightParen: return "RightParen";
        case TokenType::EndOfFile: return "EndOfFile";
        case TokenType::Unknown: return "Unknown";
        case TokenType::Dot: return "Dot";
        case TokenType::Float: return "Float";
        default: return "Unrecognized";
    }
}

// Recursively prints an expression and its children.
void printExpression(const Expression* expression, int depth = 0) {
    std::string indent(depth * 2, ' ');

    if (auto* i32 = dynamic_cast<const i32Literal*>(expression)) {
        std::cout << indent << "I32: " << i32->value << '\n';
    }
    else if (auto* floating = dynamic_cast<const FloatLiteral*>(expression)) {
        std::cout << indent << "Float: " << floating->value << '\n';
    }
    else if (auto* string = dynamic_cast<const StringLiteral*>(expression)) {
        std::cout << indent << "String: " << string->value << '\n';
    }
    else if (auto* variable = dynamic_cast<const VariableExpression*>(expression)) {
        std::cout << indent << "Variable: " << variable->name << '\n';
    }
    else if (auto* binary = dynamic_cast<const BinaryExpression*>(expression)) {
        std::cout << indent << "Binary Operator: "
                  << tokenTypeToString(binary->op) << '\n';

        printExpression(binary->left.get(), depth + 1);
        printExpression(binary->right.get(), depth + 1);
    }
    else if (auto* unary = dynamic_cast<const UnaryExpression*>(expression)) {
        std::cout << indent << "Unary Operator: "
                  << tokenTypeToString(unary->op) << '\n';

        printExpression(unary->operand.get(), depth + 1);
    }
    else {
        std::cout << indent << "Unknown expression\n";
    }
}

std::string readSourceFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file: " << filename << '\n';
        std::exit(EXIT_FAILURE);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();

    std::string contents = buffer.str();
    return contents;
}

int main(int argc, char* argv[]) {
    Lexer lexer;

    // argc is the number of command-line words, including the program name.
    // argv[0] is the program, argv[1] is the first user argument, etc.
    // Normal mode:       lumen source.lum
    // IR mode:           lumen --emit-ir source.lum [output.ll|-]
    // Executable mode:   lumen --emit-exe source.lum [output.exe]
    const bool emitIR = argc >= 2 && std::string(argv[1]) == "--emit-ir";
    const bool emitExecutable =
        argc >= 2 && std::string(argv[1]) == "--emit-exe";
    if ((!emitIR && !emitExecutable && argc != 2) ||
        (emitIR && (argc < 3 || argc > 4)) ||
        (emitExecutable && (argc < 3 || argc > 4))) {
        std::cerr << "Usage: " << argv[0]
                  << " <source.lum>\n"
                  << "       " << argv[0]
                  << " --emit-ir <source.lum> [output.ll|-]\n"
                  << "       " << argv[0]
                  << " --emit-exe <source.lum> [output.exe]\n";
        return EXIT_FAILURE;
    }

    // The source filename is argv[1] in normal mode, but argv[2] when the
    // --emit-ir flag takes argv[1].
    const std::string sourceFileName =
        argv[(emitIR || emitExecutable) ? 2 : 1];

    // Read the file, then turn its characters into Tokens using the lexer.
    std::string source = readSourceFromFile(sourceFileName);
    std::vector<Token> tokens = lexer.tokenize(source);

    // Keep the existing lexer/AST inspection mode as the default. In IR mode,
    // parse the tokens into a Program, then pass that tree to the generator.
    if (emitIR) {
        Parser parser(tokens);
        // parse() returns unique_ptr<Program>. "auto" lets C++ deduce that
        // type, and *program below gives the generator a reference to Program.
        auto program = parser.parse();

        // Code generation can reject unsupported source constructs, such as
        // using a string in arithmetic. It throws std::exception-derived
        // errors; catch them here to show a useful message and exit as failed.
        std::string ir;
        try {
            ir = generateLLVMIR(*program);
        } catch (const std::exception& error) {
            std::cerr << "LLVM IR generation error: " << error.what() << '\n';
            return EXIT_FAILURE;
        }

        // A final "-" means "write to the terminal" (standard output), which
        // is handy for a quick look. Otherwise, write the IR into a file.
        const bool writeToTerminal =
            argc == 4 && std::string(argv[3]) == "-";
        if (writeToTerminal) {
            std::cout << ir;
            return EXIT_SUCCESS;
        }

        // If the user gave an output filename, use it exactly. If not, start
        // with the source filename and change its extension to ".ll":
        // "examples/hello.lum" becomes "examples/hello.ll".
        std::filesystem::path outputPath;
        if (argc == 4) {
            outputPath = argv[3];
        } else {
            outputPath = sourceFileName;
            outputPath.replace_extension(".ll");
        }

        // ofstream is C++'s file-output stream. Opening it creates the file
        // (or truncates/replaces it if it already exists).
        std::ofstream outputFile(outputPath);
        if (!outputFile.is_open()) {
            std::cerr << "Error: Could not open LLVM IR output file: "
                      << outputPath.string() << '\n';
            return EXIT_FAILURE;
        }

        outputFile << ir;
        if (!outputFile) {
            std::cerr << "Error: Failed while writing LLVM IR to: "
                      << outputPath.string() << '\n';
            return EXIT_FAILURE;
        }

        std::cout << "Wrote LLVM IR to: " << outputPath.string() << '\n';
        return EXIT_SUCCESS;
    }

    if (emitExecutable) {
        Parser parser(tokens);
        auto program = parser.parse();
        std::string ir;
        try {
            ir = generateLLVMIR(*program);
        } catch (const std::exception& error) {
            std::cerr << "LLVM IR generation error: " << error.what() << '\n';
            return EXIT_FAILURE;
        }

        std::filesystem::path executablePath;
        if (argc == 4) {
            executablePath = argv[3];
        } else {
            executablePath = sourceFileName;
            executablePath.replace_extension(".exe");
        }

        // clang consumes the generated IR and links it with the platform's
        // C runtime, producing a native executable. Keep the intermediate IR
        // in the system temporary directory and remove it afterward.
        const auto timestamp = std::chrono::steady_clock::now()
                                   .time_since_epoch()
                                   .count();
        const std::filesystem::path irPath =
            std::filesystem::temp_directory_path() /
            ("lumen-" + std::to_string(timestamp) + ".ll");
        {
            std::ofstream irFile(irPath);
            if (!irFile.is_open()) {
                std::cerr << "Error: Could not create temporary LLVM IR file: "
                          << irPath.string() << '\n';
                return EXIT_FAILURE;
            }
            irFile << ir;
            if (!irFile) {
                std::cerr << "Error: Failed while writing temporary LLVM IR.\n";
                std::error_code ignored;
                std::filesystem::remove(irPath, ignored);
                return EXIT_FAILURE;
            }
        }

        int compilerStatus;
#ifdef _WIN32
        const std::string irFilename = irPath.string();
        const std::string executableFilename = executablePath.string();
        const char* compilerArguments[] = {
            "clang", irFilename.c_str(), "-o", executableFilename.c_str(), nullptr
        };
        compilerStatus = _spawnvp(_P_WAIT, "clang", compilerArguments);
#else
        const auto shellQuote = [](const std::string& value) {
            std::string quoted = "'";
            for (char character : value) {
                if (character == '\'') quoted += "'\\''";
                else quoted += character;
            }
            return quoted + "'";
        };
        const std::string command =
            "clang " + shellQuote(irPath.string()) + " -o " +
            shellQuote(executablePath.string());
        compilerStatus = std::system(command.c_str());
#endif
        std::error_code ignored;
        std::filesystem::remove(irPath, ignored);

        if (compilerStatus != 0) {
            std::cerr << "Error: clang failed or could not be launched (status "
                      << compilerStatus << "). Ensure clang is installed and on PATH.\n";
            return EXIT_FAILURE;
        }

        std::cout << "Wrote executable to: " << executablePath.string() << '\n';
        return EXIT_SUCCESS;
    }

    // Without --emit-ir, preserve the original development mode: show the
    // tokens and AST so the lexer/parser can be inspected while learning.
    /*
    std::cout << "Tokens produced by the lexer:\n";

    for (const Token& token : tokens) {
        std::cout << "Type: " << tokenTypeToString(token.type)
                  << " | Value: " << token.value << '\n';
    }

    Parser parser(tokens);
    auto program = parser.parse();

    std::cout << "\nAST statements: "
              << program->statements.size() << '\n';

    for (const auto& statement : program->statements) {

        if (auto* declaration =
            dynamic_cast<VariableDeclaration*>(statement.get())) {

            std::cout << "Variable Declaration: "
                    << declaration->name << '\n';

            printExpression(declaration->initializer.get());
        }

        else if (auto* print =
            dynamic_cast<PrintStatement*>(statement.get())) {

            std::cout << "Print Statement:\n";
            printExpression(print->expression.get());
        }
        else if (auto* exit =
            dynamic_cast<ExitStatement*>(statement.get())) {

            std::cout << "Exit Statement:\n";
            printExpression(print->expression.get());
        }


        else if (auto* expression =
            dynamic_cast<ExpressionStatement*>(statement.get())) {

            printExpression(expression->expression.get());
        }
    }
    */

    return 0;
}
