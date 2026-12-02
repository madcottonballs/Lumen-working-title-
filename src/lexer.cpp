#include "Token.hpp"
#include "Lexer.hpp"
#include <vector>
#include <string>
#include <cstddef>

std::vector<Token> Lexer::closePreviousToken(std::vector<Token> tokens, std::string tokenBeingBuilt) {
    if (tokenBeingBuilt == "") {
        return tokens;
    }
    if (tokenBeingBuilt == "let") {
        tokens.emplace_back(TokenType::Let, tokenBeingBuilt);
    } else if (tokenBeingBuilt == "print") {
        tokens.emplace_back(TokenType::Print, tokenBeingBuilt);
    } else {
        tokens.emplace_back(TokenType::Identifier, tokenBeingBuilt);
    }
    return tokens;
}

std::vector<Token> Lexer::tokenize(std::string source) {
    std::vector<Token> tokens;
    size_t position = 0; // char index for entire source
    size_t column = 0; // char index for current line
    size_t line = 0;
    bool inString = false;
    bool inChar = false;
    std::string tokenBeingBuilt;

    while (position < source.length()) { // main loop
        switch (source[position]) {
            case '\n':
                line++;
                tokens = closePreviousToken(tokens, tokenBeingBuilt);
                tokenBeingBuilt.clear();
                break;
            case '+':
                tokens = closePreviousToken(tokens, tokenBeingBuilt);
                tokenBeingBuilt.clear();
               tokens.emplace_back(TokenType::Plus, "+");
                break;
            case '*':
                tokens = closePreviousToken(tokens, tokenBeingBuilt);
                tokenBeingBuilt.clear();
                tokens.emplace_back(TokenType::Star, "*");
                break;
            case '/':
                tokens = closePreviousToken(tokens, tokenBeingBuilt);
                tokenBeingBuilt.clear();
                tokens.emplace_back(TokenType::Slash, "/");
                break;
            case '-':
                tokens = closePreviousToken(tokens, tokenBeingBuilt);
                tokenBeingBuilt.clear();
                tokens.emplace_back(TokenType::Minus, "-");
                break;
            case ';':
                line++;
                tokens = closePreviousToken(tokens, tokenBeingBuilt);
                tokenBeingBuilt.clear();
                tokens.emplace_back(TokenType::Semicolon, ";");
                break;
            case '(':
                tokens = closePreviousToken(tokens, tokenBeingBuilt);
                tokenBeingBuilt.clear();
                tokens.emplace_back(TokenType::LeftParen, "(");
                break;
            case ')':
                tokens = closePreviousToken(tokens, tokenBeingBuilt);
                tokenBeingBuilt.clear();
                tokens.emplace_back(TokenType::RightParen, ")");
                break;
            case '=':
                tokens = closePreviousToken(tokens, tokenBeingBuilt);
                tokenBeingBuilt.clear();

                tokens.emplace_back(TokenType::Equal, "=");
                break;
            case '\"':
                if (inString) { // means this is the end quotation mark, meaning the token being built has reached the end and can be added to the tokens vector
                    tokens.emplace_back(TokenType::String, tokenBeingBuilt);
                    tokenBeingBuilt.clear();
                    inString = false;
                } else { // means it's the start of a string
                    inString = true;
                }
                break;
            case '\'':
                if (inChar) { // means this is the end quotation mark, meaning the token being built has reached the end and can be added to the tokens vector
                    tokens.emplace_back(TokenType::String, tokenBeingBuilt);
                    tokenBeingBuilt.clear();
                    inChar = false;
                } else { // means it's the start of a char
                    inChar = true;
                }
                break;
            case ' ':
                if (!(inString || inChar)) { // makes sure the space isn't just program text
                    tokens = closePreviousToken(tokens, tokenBeingBuilt);
                    tokenBeingBuilt.clear();
                } else {
                    tokenBeingBuilt.push_back(source[position]); // adds the space to the text being built
                }
                break;
            default:
                tokenBeingBuilt.push_back(source[position]); // adds the current char to the token being built
                break;
        }

        position++;
    }

    return tokens;
}