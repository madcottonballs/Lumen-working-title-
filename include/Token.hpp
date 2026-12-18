#pragma once

#include <string>

enum class TokenType {
    // Literals and identifiers
    Identifier,
    String,
    Float,
    Bool,
    i8,
    i16,
    i32,
    i64,

    // Keywords
    Let,
    Print,
    Exit,
    TypeOf,
    TypeRef,
    Def,
    Return,
    Input,
    If,
    Else,
    Nop,
    While,
    Loop,
    Times,

    // Keywords/Operators
    And,
    Or,
    Not,

    // Operators
    Plus,
    Minus,
    Star,
    Slash,
    Assign,
    Equal,
    Dot,
    Arrow,
    Modulo,
    
    Greater,
    Less,
    GtrOrEq,
    LessOrEq,
    NotEq,

    CompoundAdd,
    CompoundSub,
    CompoundMult,
    CompoundDiv,

    // Punctuation
    Semicolon,
    LeftParen,
    RightParen,
    LeftCurly,
    RightCurly,
    Exclaim,
    Comma,

    // Special
    EndOfFile,
    Unknown
};

struct Token {
    TokenType type;
    std::string value;
};
