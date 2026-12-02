#include <iostream>
#include <vector>
#include <string>
#include "Lexer.hpp"
#include "Token.hpp"

std::string tokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::Integer: return "Integer";
        case TokenType::Identifier: return "Identifier";
        case TokenType::String: return "String";
        case TokenType::Let: return "Let";
        case TokenType::Print: return "Print";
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

int main() {
    Lexer lexer;

    std::string source;
    std::getline(std::cin, source);
    std::vector<Token> tokens = lexer.tokenize(source);

    for (const Token& token : tokens) {
        std::cout << "Type: " << tokenTypeToString(token.type)
                << " | Value: " << token.value << '\n';
    }

    return 0;
}