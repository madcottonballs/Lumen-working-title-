
#pragma once

#include <vector>
#include <memory>
#include <cstddef>

#include "Token.hpp"
#include "AST.hpp"

class Parser {
private:
    std::vector<Token> tokens;
    std::size_t position = 0;

    // Token navigation
    const Token& currentToken() const;
    const Token& advance();
    bool match(TokenType type);
    bool check(TokenType type) const;

    // Expression parsing
    std::unique_ptr<Expression> parsePrimary();
    std::unique_ptr<Expression> parseFunctionCall(std::string functionName);
    std::unique_ptr<Expression> parseInputExpression();
    std::unique_ptr<Expression> parsePrintExpression();
    std::unique_ptr<Expression> parseTypeOfExpression();  
    std::unique_ptr<Expression> parseBooleanOpers();
    std::unique_ptr<Expression> parseArrowExpression(); 
    std::unique_ptr<Expression> parseUnary();
    std::unique_ptr<Expression> parseMultiplication();
    std::unique_ptr<Expression> parseAddition();

    // Statement parsing
    std::unique_ptr<Statement> parseStatement();
    std::unique_ptr<Statement> parseVariableDeclaration();
    std::unique_ptr<Statement> parsePrintStatement();
    std::unique_ptr<Statement> parseExitStatement();
    std::unique_ptr<Statement> parseReassignStatement();
    std::unique_ptr<Statement> parseFunctionDef();
    std::unique_ptr<Statement> parseReturnStatement();
    std::unique_ptr<Statement> parseIfStatement();
    std::unique_ptr<Statement> parseNopStatement();
    std::unique_ptr<Statement> parseWhileStatement();
    std::unique_ptr<Statement> parseAnyLoopStatement();
    std::unique_ptr<Statement> parseCompoundStatement(std::string operation);
    
    std::vector<std::unique_ptr<Statement>> helper_FindClosingCurly();

public:
    explicit Parser(std::vector<Token> tokens);
    std::unique_ptr<Program> parse();
};
