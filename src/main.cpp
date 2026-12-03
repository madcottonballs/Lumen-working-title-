
#include <iostream>
#include <vector>
#include <string>

#include <fstream>
#include <sstream>
#include <cstdlib>

#include "Lexer.hpp"
#include "Token.hpp"
#include "Parser.hpp"

// Converts token types into readable names.
std::string tokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::Integer: return "Integer";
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

    if (auto* integer = dynamic_cast<const IntegerLiteral*>(expression)) {
        std::cout << indent << "Integer: " << integer->value << '\n';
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

    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <source.lum>\n";
        return EXIT_FAILURE;
    }

    std::string sourceFileName = argv[1];

    std::string source = readSourceFromFile(sourceFileName);

    std::vector<Token> tokens = lexer.tokenize(source);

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
    

    return 0;
}
