#pragma once

#include <string>
#include <vector>
#include "Token.hpp"

class Lexer {
public:
    Lexer() = default;

    std::vector<Token> tokenize(std::string source);
    std::vector<Token> closePreviousToken(std::vector<Token> tokens, std::string tokenBeingBuilt);
    std::string preProcessing(std::string& source);
};