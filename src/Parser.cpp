
#include "Parser.hpp"

#include <utility>
#include <iostream>
#include <cstdlib>
#include <string>
#include <cstdint>

namespace {
[[noreturn]] void parserError(const char* message) {
    std::cerr << "Error: " << message << '\n';
    std::exit(EXIT_FAILURE);
}
}

// Constructor
Parser::Parser(std::vector<Token> tokens)
    : tokens(std::move(tokens)) {}

// Returns the current token.
const Token& Parser::currentToken() const {
    if (position >= tokens.size()) {
        parserError("Unexpected end of token stream.");
    }

    return tokens[position];
}

// Consumes the current token.
const Token& Parser::advance() {
    const Token& token = currentToken();
    position++;
    return token;
}

// Consumes a token if it matches.
bool Parser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }

    return false;
}

// Checks the current token without consuming it.
bool Parser::check(TokenType type) const {
    if (position >= tokens.size()) {
        return false;
    }

    return currentToken().type == type;
}

// ---------------- EXPRESSION PARSING ----------------

// Literals, variables and parenthesized expressions.
std::unique_ptr<Expression> Parser::parsePrimary() {

    if (match(TokenType::i8)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<i8Literal>(
            std::stoll(token.value)
        );
    }
    if (match(TokenType::i16)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<i16Literal>(
            std::stoll(token.value)
        );
    }
    if (match(TokenType::i32)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<i32Literal>(
            std::stoll(token.value)
        );
    }
    if (match(TokenType::i64)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<i64Literal>(
            std::stoll(token.value)
        );
    }
    if (match(TokenType::u8)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<u8Literal>(
            std::stoll(token.value)
        );
    }
    if (match(TokenType::u16)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<u16Literal>(
            std::stoll(token.value)
        );
    }
    if (match(TokenType::u32)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<u32Literal>(
            std::stoll(token.value)
        );
    }
    if (match(TokenType::u64)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<u64Literal>(
            std::stoll(token.value)
        );
    }

    if (match(TokenType::Float)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<FloatLiteral>(
            std::stod(token.value)
        );
    }

    if (match(TokenType::String)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<StringLiteral>(token.value);
    }

    if (match(TokenType::Identifier)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<VariableExpression>(token.value);
    }

    if (match(TokenType::Print)) {
        return parsePrintExpression();
    }

    if (match(TokenType::TypeOf)) {
        return parseTypeOfExpression();
    }


    if (match(TokenType::LeftParen)) {
        auto expression = parseAddition();

        if (!match(TokenType::RightParen)) {
            parserError("Expected closing parenthesis.");
        }

        return expression;
    }

    parserError("Expected an expression.");
}

std::unique_ptr<Expression> Parser::parsePrintExpression() {
    if (!match(TokenType::LeftParen)) {
        parserError("Expected '(' after 'print'.");
    }

    auto expression = parseAddition();

    if (!match(TokenType::RightParen)) {
        parserError("Expected ')' after print expression.");
    }

    return std::make_unique<PrintExpression>(std::move(expression));
}

std::unique_ptr<Expression> Parser::parseTypeOfExpression() {
    if (!match(TokenType::LeftParen)) {
        parserError("Expected '(' after 'typeOf'.");
    }

    auto expression = parseAddition();

    if (!match(TokenType::RightParen)) {
        parserError("Expected ')' after typeOf expression.");
    }

    return std::make_unique<TypeOfExpression>(std::move(expression));
}


// Unary minus.
std::unique_ptr<Expression> Parser::parseUnary() {

    if (match(TokenType::Minus)) {
        return std::make_unique<UnaryExpression>(
            TokenType::Minus,
            parseUnary()
        );
    }

    return parsePrimary();
}

// Multiplication and division.
std::unique_ptr<Expression> Parser::parseMultiplication() {

    auto left = parseUnary();

    while (check(TokenType::Star) || check(TokenType::Slash)) {

        TokenType op = advance().type;
        auto right = parseUnary();

        left = std::make_unique<BinaryExpression>(
            std::move(left),
            op,
            std::move(right)
        );
    }

    return left;
}

// Addition and subtraction. Also parses multiplication, division, and unary for both sides.
std::unique_ptr<Expression> Parser::parseAddition() {

    auto left = parseMultiplication();

    while (check(TokenType::Plus) || check(TokenType::Minus)) {

        TokenType op = advance().type;
        auto right = parseMultiplication();

        left = std::make_unique<BinaryExpression>(
            std::move(left),
            op,
            std::move(right)
        );
    }

    return left;
}

// ---------------- STATEMENT PARSING ----------------

// Chooses which statement parser to use.
std::unique_ptr<Statement> Parser::parseStatement() {

    if (check(TokenType::Let)) {
        return parseVariableDeclaration();
    }

    if (check(TokenType::Print)) {
        return parsePrintStatement();
    }

    if (check(TokenType::Exit)) {
        return parseExitStatement();
    }

    if (check(TokenType::Identifier)) { // smth like "x = 10;"
        return parseReassignStatement();
    }


    // Otherwise, treat it as an expression statement.
    auto expression = parseAddition();

    if (!match(TokenType::Semicolon)) {
        parserError("Expected ';' after expression.");
    }

    return std::make_unique<ExpressionStatement>(
        std::move(expression)
    );
}

// Parses: let name = expression;
std::unique_ptr<Statement> Parser::parseVariableDeclaration() { // correct syntax: let name = expression;

    advance(); // Consume 'let'.

    if (!check(TokenType::Identifier)) {
        parserError("Expected variable name after 'let'.");
    }

    std::string name = advance().value;

    if (!match(TokenType::Equal)) {
        parserError("Expected '=' after variable name.");
    }

    auto initializer = parseAddition(); // Parse the expression that initializes the variable.

    if (!match(TokenType::Semicolon)) {
        parserError("Expected ';' after variable declaration.");
    }

    return std::make_unique<VariableDeclaration>(
        name,
        std::move(initializer)
    ); // Packages the variable name and initializer into a VariableDeclaration statement.
}

std::unique_ptr<Statement> Parser::parseReassignStatement() { // correct syntax: name = expression;
    
    if (!check(TokenType::Identifier)) { // checks but doesnt consume
        parserError("Expected variable name for a reassignment statement");
    }

    std::string name = currentToken().value;

    advance(); // consumes the variable name token

    if (!match(TokenType::Equal)) {
        parserError("Expected '=' after variable name.");
    }

    auto newValue = parseAddition(); // Parse the expression that is the newvalue for the variable.

    if (!match(TokenType::Semicolon)) {
        parserError("Expected ';' after variable declaration.");
    }

    return std::make_unique<VariableReassignment>(
        name,
        std::move(newValue)
    ); // Packages the variable name and newValue into a VariableReassignment statement.
}
// Parses: print expression;
std::unique_ptr<Statement> Parser::parsePrintStatement() { // correct syntax: print(expression);

    advance(); // Consume 'print'.

    // match() checks for the token and consumes it. Using check() here would
    // only look at '(' without advancing, leaving the parser in the wrong
    // place when it tries to read the expression inside print(...).
    if (!match(TokenType::LeftParen)) {
        parserError("Expected '(' after 'print'.");
    }

    auto expression = parseAddition(); // Parse the expression to be printed.

    if (!match(TokenType::RightParen)) {
        parserError("Expected ')' after print statement.");
    }

    if (!match(TokenType::Semicolon)) {
        parserError("Expected ';' after print statement.");
    }

    return std::make_unique<PrintStatement>(
        std::move(expression)
    );
}

std::unique_ptr<Statement> Parser::parseExitStatement() { // correct syntax: exit(expression)

    advance(); // Consume 'exit'.

    if (!match(TokenType::LeftParen)) {
        parserError("Expected '(' after 'exit'.");
    }

    auto expression = parseAddition(); // Parse the expression to be exited.

    if (!match(TokenType::RightParen)) {
        parserError("Expected ')' after exit statement.");
    }

    if (!match(TokenType::Semicolon)) {
        parserError("Expected ';' after exit statement.");
    }

    return std::make_unique<ExitStatement>(
        std::move(expression)
    );
}

// ---------------- PROGRAM PARSING ----------------

// Parses statements until the token stream is exhausted.
std::unique_ptr<Program> Parser::parse() {

    auto program = std::make_unique<Program>();

    while (position < tokens.size()) {

        program->statements.push_back(parseStatement());
    }

    return program;
}
