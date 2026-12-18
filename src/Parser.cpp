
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
    if (match(TokenType::Bool)) {
        const Token& token = tokens[position - 1];
        if (token.value == "true") {
            return std::make_unique<BoolLiteral>(1);
        } else if (token.value == "false") {
            return std::make_unique<BoolLiteral>(0);
        }
    }
    if (match(TokenType::i8)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<i8Literal>(
            static_cast<std::int8_t>(std::stoll(token.value))
        );
    }
    if (match(TokenType::i16)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<i16Literal>(
            static_cast<std::int16_t>(std::stoll(token.value))
        );
    }
    if (match(TokenType::i32)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<i32Literal>(
            static_cast<std::int32_t>(std::stoll(token.value))
        );
    }
    if (match(TokenType::i64)) {
        const Token& token = tokens[position - 1];
        return std::make_unique<i64Literal>(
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
        if (check(TokenType::LeftParen)) {
            return parseFunctionCall(token.value);
        }
        return std::make_unique<VariableExpression>(token.value);
    }

    if (match(TokenType::Print)) {
        return parsePrintExpression();
    }

    if (match(TokenType::TypeOf)) {
        return parseTypeOfExpression();
    }

    if (match(TokenType::Input)) {
        return parseInputExpression();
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
// ============================================= Parse expressions helpers ============================================= 
std::unique_ptr<Expression> Parser::parseFunctionCall(std::string functionName) {
    match(TokenType::LeftParen);
    std::vector<std::unique_ptr<Expression>> arguments;
    if (!check(TokenType::RightParen)) {
        do {
            arguments.push_back(parseAddition());
        } while (match(TokenType::Comma));
    }
    if (!match(TokenType::RightParen)) {
        parserError("Expected ')' after function arguments.");
    }
    return std::make_unique<FunctionCallExpression>(
        std::move(functionName), std::move(arguments)
    );
}

std::unique_ptr<Expression> Parser::parseInputExpression() {
    if (!match(TokenType::LeftParen)) {
        parserError("Expected '(' after 'input'.");
    }
    if (!match(TokenType::RightParen)) {
        parserError("Expected ')' after 'input'.");
    }
    return std::make_unique<InputExpression>();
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

std::unique_ptr<Expression> Parser::parseArrowExpression() { // [expression] -> [TypeRef]

    auto expression = parseAddition(); // parse the expression

    if (!match(TokenType::Arrow)) {
        parserError("Expected arrow operator between expression and a TypeRef");
    }

    if (!check(TokenType::TypeRef)) {
        parserError("Expected TypeRef after arrow operator");
    }
    const std::string destinationType = currentToken().value;

    advance(); // consume typeRef

    return std::make_unique<ArrowExpression>(
        std::move(expression), destinationType
    );
}

// Unary minus.
std::unique_ptr<Expression> Parser::parseUnary() {

    if (match(TokenType::Minus)) {
        return std::make_unique<UnaryExpression>(
            TokenType::Minus,
            parseUnary()
        );
    } else if (match(TokenType::Not)) {
        return std::make_unique<UnaryExpression>(
            TokenType::Not,
            parseUnary()
        );
    }

    return parsePrimary();
}

// Multiplication and division.
std::unique_ptr<Expression> Parser::parseMultiplication() {

    auto left = parseBooleanOpers();

    while (check(TokenType::Star) || check(TokenType::Slash) || check(TokenType::Modulo)) {

        TokenType op = advance().type;
        auto right = parseBooleanOpers();

        left = std::make_unique<BinaryExpression>(
            std::move(left),
            op,
            std::move(right)
        );
    }

    return left;
}

// Boolean algebra.
std::unique_ptr<Expression> Parser::parseBooleanOpers() {

    auto left = parseUnary();

    while (check(TokenType::Equal) || check(TokenType::Greater) || check(TokenType::Less) || check(TokenType::NotEq) || check(TokenType::GtrOrEq) || check(TokenType::LessOrEq) || check(TokenType::And) || check(TokenType::Or)) { // add OR checks for each boolean operator as it gets added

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


// Addition and subtraction. Also parses multiplication, division, and boolean opers, unary for both sides.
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

    // A cast applies to the expression parsed so far: value -> type.
    if (match(TokenType::Arrow)) {
        if (!check(TokenType::TypeRef)) {
            parserError("Expected TypeRef after arrow operator");
        }
        const std::string destinationType = currentToken().value;
        advance();
        left = std::make_unique<ArrowExpression>(
            std::move(left), destinationType
        );
    }

    return left;
}

// ============================================= STATEMENT PARSING ============================================= 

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

    if (check(TokenType::Return)) {
        return parseReturnStatement();
    }

    if (check(TokenType::Identifier) && position + 1 < tokens.size() &&
        tokens[position + 1].type == TokenType::Assign) {
        return parseReassignStatement();
    }

    if (check(TokenType::Identifier) && position + 1 < tokens.size() &&
        tokens[position + 1].type == TokenType::CompoundAdd) {
        return parseCompoundStatement("add");
    }

    if (check(TokenType::Identifier) && position + 1 < tokens.size() &&
        tokens[position + 1].type == TokenType::CompoundSub) {
        return parseCompoundStatement("sub");
    }

    if (check(TokenType::Identifier) && position + 1 < tokens.size() &&
        tokens[position + 1].type == TokenType::CompoundMult) {
        return parseCompoundStatement("mult");
    }

    if (check(TokenType::Identifier) && position + 1 < tokens.size() &&
        tokens[position + 1].type == TokenType::CompoundDiv) {
        return parseCompoundStatement("div");
    }

    if (check(TokenType::Def)) {
        return parseFunctionDef();
    }

    if (check(TokenType::If)) {
        return parseIfStatement(); // also parses the else branch if it exists
    }

    if (check(TokenType::Nop)) {
        return parseNopStatement();
    }
    
    if (check(TokenType::While)) {
        return parseWhileStatement();
    }

    if (check(TokenType::Loop)) {
        return parseAnyLoopStatement();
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

    if (!match(TokenType::Assign)) {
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

    if (!match(TokenType::Assign)) {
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

std::unique_ptr<Statement> Parser::parseCompoundStatement(std::string operation) { // correct syntax: name += expression;
    
    if (!check(TokenType::Identifier)) { // checks but doesnt consume
        parserError("Expected variable name for a compound statement");
    }

    std::string name = currentToken().value;

    advance(); // consumes the variable name token

    if (operation == "add") {
        if (!match(TokenType::CompoundAdd)) {
            parserError("Expected '+=' after variable name.");
        }
    } else if (operation == "sub") {
        if (!match(TokenType::CompoundSub)) {
            parserError("Expected '-=' after variable name.");
        }
    } else if (operation == "mult") {
        if (!match(TokenType::CompoundMult)) {
            parserError("Expected '*=' after variable name.");
        }
    } else if (operation == "div") {
        if (!match(TokenType::CompoundDiv)) {
            parserError("Expected '/=' after variable name.");
        }
    } else {
        parserError("Valid operations are add, sub, mult, and div");
    }


    auto newValue = parseAddition(); // Parse the expression that is the newvalue for the variable.

    if (!match(TokenType::Semicolon)) {
        parserError("Expected ';' after variable declaration.");
    }

    if (operation == "add") {
        return std::make_unique<CompoundAdd>(name, std::move(newValue)); 
    } else if (operation == "sub") {
        return std::make_unique<CompoundSub>(name, std::move(newValue)); 
    } else if (operation == "mult") {
        return std::make_unique<CompoundMul>(name, std::move(newValue)); 
    } else if (operation == "div") {
        return std::make_unique<CompoundDiv>(name, std::move(newValue)); 
    } else {
        parserError("Valid operations are add, sub, mult, and div");
    }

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

// Parses: if statement;
std::unique_ptr<Statement> Parser::parseIfStatement() { // correct syntax: if |Bool| {};

    advance(); // Consume 'if'.

    auto expression = parseAddition(); // Parse the expression

    if (!match(TokenType::LeftCurly)) {
        parserError("Expected opening curly bracket after Bool in an if statement.");
    }

    // find closing curly bracket for then branch
    std::vector<std::unique_ptr<Statement>> Thenbody;
    int nested = 1;
    while (true) {
        if (position >= tokens.size()) {
            parserError("Expected '}' after if body.");
        }
        if (check(TokenType::LeftCurly)) {
            nested++;
        }
        if (check(TokenType::RightCurly)) {
            nested--;
            if (nested == 0) {
                break;
            }
        }
        Thenbody.push_back(parseStatement());
    }

    advance(); // consume the closing curly bracket

    if (match(TokenType::Else)) { // if this is an if statement WITH an else branch, we need to package the Statement with the else body as well
        if (!match(TokenType::LeftCurly)) {
            parserError("Expected opening curly bracket after else statement.");
        }

        // find closing curly bracket for else branch
        std::vector<std::unique_ptr<Statement>> Elsebody;
        int nested = 1;
        while (true) {
            if (position >= tokens.size()) {
                parserError("Expected '}' after else body.");
            }
            if (check(TokenType::LeftCurly)) {
                nested++;
            }
            if (check(TokenType::RightCurly)) {
                nested--;
                if (nested == 0) {
                    break;
                }
            }
            Elsebody.push_back(parseStatement());
        }

        advance(); // consume the closing curly bracket for else branch

        return std::make_unique<IfElseStatement>(
            std::move(expression),
            std::move(Thenbody),
            std::move(Elsebody)
        );
    } else { // if this is just an if statement with no else branch
        return std::make_unique<IfStatement>(
            std::move(expression),
            std::move(Thenbody)
        );
    }

}

std::unique_ptr<Statement> Parser::parseWhileStatement() { // correct syntax: while |bool| { };

    advance(); // Consume 'if'.

    auto expression = parseAddition(); // Parse the expression

    if (!match(TokenType::LeftCurly)) {
        parserError("Expected opening curly bracket after Bool in a while statement.");
    }

    // find closing curly bracket for while body
    std::vector<std::unique_ptr<Statement>> body = helper_FindClosingCurly();
    
    return std::make_unique<WhileStatement>(
            std::move(expression),
            std::move(body)
        );
    }

// This function is the master-current function for the three types of loops that all use the loop keyword
// This function determines which type of loop it is and then returns that loop AST node
// Three valid syntaxes:
// loop { body }
// loop |identifier| { body }
// loop |identifier|, |expression| times { body }
std::unique_ptr<Statement> Parser::parseAnyLoopStatement() {
    advance(); // consume the Loop token

    if (match(TokenType::LeftCurly)) { // means this is an UnCondLoop
        auto body = helper_FindClosingCurly();
        return std::make_unique<UnCondLoopStatement>(std::move(body));
    }

    std::string name;
    if (check(TokenType::Identifier)) {

        name = currentToken().value;
        advance();

        if (match(TokenType::Comma)) { // specified loop
            auto expression = parseAddition(); // Parse the expression

            if (!match(TokenType::Times)) {
                parserError("Expected times keyword following expression in a specified loop statement");
            }

            if (!match(TokenType::LeftCurly)) {
                parserError("Expected a opening curly bracket before body statement for specified loop statement");
            }

            auto body = helper_FindClosingCurly();

            return std::make_unique<SpecifiedLoopStatement>(std::move(body), std::move(name), std::move(expression));

        } else if (match(TokenType::LeftCurly)) { // iterative loop
            auto body = helper_FindClosingCurly();
            return std::make_unique<IterativeLoopStatement>(std::move(body), std::move(name));
        } else {
            parserError("Unknown syntax for a Loop statement, expected a comma or opening curly bracket after identifier in Loop statement");
        }
    } else {
        parserError("Unknown syntax for a Loop statement, expected an identifier or opening curly bracket after Loop keyword");
    }
}

// Expects the cursor to be AT THE NEXT TOKEN AFTER an opening curly bracket
std::vector<std::unique_ptr<Statement>> Parser::helper_FindClosingCurly() {
    // find closing curly bracket
    std::vector<std::unique_ptr<Statement>> body;
    int nested = 1;
    while (true) {
        if (position >= tokens.size()) {
            parserError("Expected '}' after body for a control flow statement.");
        }
        if (check(TokenType::LeftCurly)) {
            nested++;
        }
        if (check(TokenType::RightCurly)) {
            nested--;
            if (nested == 0) {
                break;
            }
        }
        body.push_back(parseStatement());
    }
    advance(); // consume the closing curly bracket
    return body;
}

std::unique_ptr<Statement> Parser::parseFunctionDef() { // correct syntax: def Identifier(TypeRef Identifier, TypeRef Identifier) -> TypeRef;

    advance(); // Consume 'def'.

    // match() checks for the token and consumes it. Check() only checks.
    if (!check(TokenType::Identifier)) {
        parserError("Expected an identifier after 'def'.");
    }

    Token functionName = advance();
    Token functionType;

    if (!match(TokenType::LeftParen)) {
        parserError("Expected '(' after identifier in function definition statement.");
    }

    std::vector<Token> paramTypes;
    std::vector<Token> paramNames;

    bool inParams = true;

    while (inParams) { // loop over the params, populating the types and names into the paramTypes and paramNames vectors
        if (check(TokenType::TypeRef)) {
            paramTypes.push_back(currentToken());
            advance();
            if (check(TokenType::Identifier)) {
                paramNames.push_back(currentToken());       // Add current token to paramNames
                advance();                                  // next token
                if (!match(TokenType::Comma)) {             // if token is not a comma, we've exhuasted the list of params. if it is, loop again
                    inParams = false;
                }
            } else {
                parserError("Expected an identifier after a type reference in parameters");
            }
        } else {
            inParams = false;
        }
    }

    if (!match(TokenType::RightParen)) {
        parserError("Expected '(' after identifier in function definition statement.");
    }

    if (!match(TokenType::Arrow)) {
        parserError("Expected arrow operator specifying return type in function definition statement.");
    }

    if (check(TokenType::TypeRef)) {
        functionType = currentToken();
        advance();
    } else {
        parserError("Expected type reference after arrow operator in function definition.");
    }

    if (!match(TokenType::LeftCurly)) {
        parserError("Expected '{' after function definition statement.");
    }

    // find closing curly bracket
    std::vector<std::unique_ptr<Statement>> body;
    int nested = 1;
    while (true) {
        if (position >= tokens.size()) {
            parserError("Expected '}' after function body.");
        }
        if (check(TokenType::LeftCurly)) {
            nested++;
        }
        if (check(TokenType::RightCurly)) {
            nested--;
            if (nested == 0) {
                break;
            }
        }
        body.push_back(parseStatement());
    }
    advance(); // Consume the function's closing brace.

    return std::make_unique<FunctionDecStatement>(
        std::move(functionName.value),
        std::move(paramNames),
        std::move(paramTypes),
        std::move(functionType.value),
        std::move(body)
    );
}

std::unique_ptr<Statement> Parser::parseReturnStatement() {
    advance(); // consume the return
    
    if (!match(TokenType::LeftParen)) {
        parserError("Expected '(' after 'return'.");
    }

    auto expression = parseAddition(); // Parse the expression to be returned.

    if (!match(TokenType::RightParen)) {
        parserError("Expected ')' after return statement.");
    }

    if (!match(TokenType::Semicolon)) {
        parserError("Expected ';' after return statement.");
    }

    return std::make_unique<ReturnStatement>(std::move(expression));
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

std::unique_ptr<Statement> Parser::parseNopStatement() { // correct syntax: nop
    advance(); // Consume 'nop'.
    return std::make_unique<NopStatement>(); 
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
