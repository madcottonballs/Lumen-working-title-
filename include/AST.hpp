
#pragma once

#include <string>
#include <vector>
#include <memory>
#include <cstdint>
#include <utility>

#include "Token.hpp"

// ============================================================
// AST BASE CLASSES
// ============================================================

// Every node in our AST derives from ASTNode.
// The virtual destructor ensures that derived objects are
// properly destroyed when owned through a base-class pointer.
class ASTNode {
public:
    virtual ~ASTNode() = default;
};


// Expressions are AST nodes that represent values.
//
// Examples:
//     10
//     x
//     10 + 20
//     -5
class Expression : public ASTNode {
public:
    virtual ~Expression() = default;
};


// Statements are AST nodes that represent instructions.
//
// Examples:
//     let x = 10;
//     print(x);
//
class Statement : public ASTNode {
public:
    virtual ~Statement() = default;
};


// ============================================================
// PROGRAM
// ============================================================

// The root of the AST.
//
// A Program owns all the top-level statements in a source file.
// For example:
//
//     let x = 10;
//     print(x);
//
// Would produce a Program containing two statements.
class Program : public ASTNode {
public:
    std::vector<std::unique_ptr<Statement>> statements;
};


// ============================================================
// LITERAL EXPRESSIONS
// ============================================================

class BoolLiteral : public Expression {
public:
    bool value;

    explicit BoolLiteral(bool value)
        : value(value) {}
};


// Represents an integer literal.
//
// Example: 42

class i8Literal : public Expression {
public:
    std::int8_t value;

    explicit i8Literal(std::int8_t value)
        : value(value) {}
};

class i16Literal : public Expression {
public:
    std::int16_t value;

    explicit i16Literal(std::int16_t value)
        : value(value) {}
};

class i32Literal : public Expression {
public:
    std::int32_t value;

    explicit i32Literal(std::int32_t value)
        : value(value) {}
};

class i64Literal : public Expression {
public:
    std::int64_t value;

    explicit i64Literal(std::int64_t value)
        : value(value) {}
};

// Represents a floating-point literal.
//
// Example: 3.14
class FloatLiteral : public Expression {
public:
    double value;

    explicit FloatLiteral(double value)
        : value(value) {}
};


// Represents a string literal.
//
// Example: "hello world"
class StringLiteral : public Expression {
public:
    std::string value;

    explicit StringLiteral(std::string value)
        : value(std::move(value)) {}
};


// ============================================================
// VARIABLE EXPRESSIONS
// ============================================================

// Represents accessing a variable.
//
// Example: x
//
// This is different from a variable declaration.
// A VariableExpression refers to an existing variable.
class VariableExpression : public Expression {
public:
    std::string name;

    explicit VariableExpression(std::string name)
        : name(std::move(name)) {}
};


// ============================================================
// OPERATOR EXPRESSIONS
// ============================================================

// Represents an operation with one operand.
//
// Examples:
//     -5
//
// The operator is stored as a TokenType.
// The operand is another Expression node.
class UnaryExpression : public Expression {
public:
    TokenType op;
    std::unique_ptr<Expression> operand;

    UnaryExpression(
        TokenType op,
        std::unique_ptr<Expression> operand
    )
        : op(op), operand(std::move(operand)) {}
};


// Represents an operation with two operands.
//
// Examples:
//     10 + 20
//     x - 5
//     4 * 3
//
// Each operand can itself be another expression.
// This allows expressions to be nested.
class BinaryExpression : public Expression {
public:
    std::unique_ptr<Expression> left;
    TokenType op;
    std::unique_ptr<Expression> right;

    BinaryExpression(
        std::unique_ptr<Expression> left,
        TokenType op,
        std::unique_ptr<Expression> right
    )
        : left(std::move(left)),
          op(op),
          right(std::move(right)) {}
};


// ============================================================
// STATEMENT NODES
// ============================================================

// Represents a variable declaration.
//
// Example:
//     let x = 10;
//
// name holds "x".
// initializer holds the expression representing 10.
//
// The initializer is an Expression because it could also be:
//     let x = 10 + 20;
//
class VariableDeclaration : public Statement {
public:
    std::string name;
    std::unique_ptr<Expression> initializer;

    VariableDeclaration(
        std::string name,
        std::unique_ptr<Expression> initializer
    )
        : name(std::move(name)),
          initializer(std::move(initializer)) {}
};

class VariableReassignment : public Statement {
public:
    std::string name;
    std::unique_ptr<Expression> newValue;

    VariableReassignment(
        std::string name,
        std::unique_ptr<Expression> newValue
    )
        : name(std::move(name)),
          newValue(std::move(newValue)) {}
};

class CompoundAdd : public Statement {
public:
    std::string name;
    std::unique_ptr<Expression> newValue;

    CompoundAdd(
        std::string name,
        std::unique_ptr<Expression> newValue
    )
        : name(std::move(name)),
          newValue(std::move(newValue)) {}
};

class CompoundSub : public Statement {
public:
    std::string name;
    std::unique_ptr<Expression> newValue;

    CompoundSub(
        std::string name,
        std::unique_ptr<Expression> newValue
    )
        : name(std::move(name)),
          newValue(std::move(newValue)) {}
};

class CompoundMul : public Statement {
public:
    std::string name;
    std::unique_ptr<Expression> newValue;

    CompoundMul(
        std::string name,
        std::unique_ptr<Expression> newValue
    )
        : name(std::move(name)),
          newValue(std::move(newValue)) {}
};

class CompoundDiv : public Statement {
public:
    std::string name;
    std::unique_ptr<Expression> newValue;

    CompoundDiv(
        std::string name,
        std::unique_ptr<Expression> newValue
    )
        : name(std::move(name)),
          newValue(std::move(newValue)) {}
};




// Represents a print statement.
//
// Example:
//     print(x + 10);
//
// The expression is what gets printed.
class PrintStatement : public Statement {
public:
    std::unique_ptr<Expression> expression;

    explicit PrintStatement(
        std::unique_ptr<Expression> expression
    )
        : expression(std::move(expression)) {}
};

class ExitStatement : public Statement {
public:
    std::unique_ptr<Expression> expression;

    explicit ExitStatement(
        std::unique_ptr<Expression> expression
    )
        : expression(std::move(expression)) {}
};

class NopStatement : public Statement {
public:
    NopStatement() = default;
};

// ============================================================
// CONTROL FLOW
// ============================================================
class FunctionDecStatement : public Statement {
public:
    std::string functionName;
    std::vector<Token> paramNames;
    std::vector<Token> paramTypes;
    std::string functionType;
    std::vector<std::unique_ptr<Statement>> body;

    FunctionDecStatement(
        std::string functionName,
        std::vector<Token> paramNames,
        std::vector<Token> paramTypes,
        std::string functionType,
        std::vector<std::unique_ptr<Statement>> body
    )
        : functionName(std::move(functionName)),
          paramNames(std::move(paramNames)),
          paramTypes(std::move(paramTypes)),
          functionType(std::move(functionType)),
          body(std::move(body)) {}
};

class ReturnStatement : public Statement {
public:
    std::unique_ptr<Expression> expression;

    explicit ReturnStatement(std::unique_ptr<Expression> expression)
        : expression(std::move(expression)) {}
};

class IfStatement : public Statement {
public:
    std::unique_ptr<Expression> expression;
    std::vector<std::unique_ptr<Statement>> body;

    explicit IfStatement(
        std::unique_ptr<Expression> expression, std::vector<std::unique_ptr<Statement>> body
    )
        : expression(std::move(expression)),
         body(std::move(body)) {}
};

class IfElseStatement : public Statement {
public:
    std::unique_ptr<Expression> expression;
    std::vector<std::unique_ptr<Statement>> Thenbody;
    std::vector<std::unique_ptr<Statement>> Elsebody;

    explicit IfElseStatement(
        std::unique_ptr<Expression> expression, std::vector<std::unique_ptr<Statement>> Thenbody, std::vector<std::unique_ptr<Statement>> Elsebody
    )
        : expression(std::move(expression)),
         Thenbody(std::move(Thenbody)),
         Elsebody(std::move(Elsebody)) {}
};

class FunctionCallExpression : public Expression {
public:
    std::string functionName;
    std::vector<std::unique_ptr<Expression>> arguments;

    FunctionCallExpression(
        std::string functionName,
        std::vector<std::unique_ptr<Expression>> arguments
    ) : functionName(std::move(functionName)),
        arguments(std::move(arguments)) {}
};

class WhileStatement : public Statement {
public:
    std::unique_ptr<Expression> expression;
    std::vector<std::unique_ptr<Statement>> body;

    explicit WhileStatement(
        std::unique_ptr<Expression> expression, std::vector<std::unique_ptr<Statement>> body
    )
        : expression(std::move(expression)),
         body(std::move(body)) {}
};

class UnCondLoopStatement : public Statement {
public:
    std::vector<std::unique_ptr<Statement>> body;

    explicit UnCondLoopStatement(
        std::vector<std::unique_ptr<Statement>> body
    )
        : body(std::move(body)) {}
};

class IterativeLoopStatement : public Statement {
public:
    std::vector<std::unique_ptr<Statement>> body;
    std::string name; // name of the new variable

    explicit IterativeLoopStatement(
        std::vector<std::unique_ptr<Statement>> body,
        std::string name
    )
        : body(std::move(body)),
        name(std::move(name)) {}
};

class SpecifiedLoopStatement : public Statement {
public:
    std::vector<std::unique_ptr<Statement>> body;
    std::string name; // name of the new variable
    std::unique_ptr<Expression> times; // how many times we're looping 

    explicit SpecifiedLoopStatement(
        std::vector<std::unique_ptr<Statement>> body,
        std::string name,
        std::unique_ptr<Expression> times
    )
        : body(std::move(body)),
        name(std::move(name)),
        times(std::move(times)) {}
};



// ============================================================
// EXPRESSION NODES
// ============================================================

// Represents print(...) when its printf result is used as an expression.
class PrintExpression : public Expression {
public:
    std::unique_ptr<Expression> expression;

    explicit PrintExpression(std::unique_ptr<Expression> expression)
        : expression(std::move(expression)) {}
};

class TypeOfExpression : public Expression { // the TypeOfExpression class inherits from Expression class
public:
    std::unique_ptr<Expression> expression; // the TypeOfExpression class holds a Expression* called expression

    explicit TypeOfExpression(std::unique_ptr<Expression> expression) // this defines the constructor for TypeOfExpression. When you create a instance, you must pass an expression in.
        : expression(std::move(expression)) {} // The constructor receives a unique_ptr and transfers ownership of its object into the class member.
};

class ArrowExpression : public Expression {
public:
    std::unique_ptr<Expression> expression;
    std::string destType;

    explicit ArrowExpression(std::unique_ptr<Expression> expression, std::string destType)
        : expression(std::move(expression)), destType(std::move(destType)) {}
};


class InputExpression : public Expression {
public:
    InputExpression() = default;
};



// Represents an expression used as a statement.
//
// Example:
//     someFunction();
//
// This gives us room to support standalone expressions
// without requiring them to be part of a declaration.
// Have no idea where this is used but if i delete it it wont compile
// DO NOT REMOVE
class ExpressionStatement : public Statement {
public:
    std::unique_ptr<Expression> expression;

    explicit ExpressionStatement(
        std::unique_ptr<Expression> expression
    )
        : expression(std::move(expression)) {}
};
