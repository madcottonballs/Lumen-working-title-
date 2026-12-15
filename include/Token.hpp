#pragma once

#include <string>

enum class TokenType {
    // Literals and identifiers
    Identifier,
    String,
    Float,
    Boolean,
    i8,
    i16,
    i32,
    i64,
    u8,
    u16,
    u32,
    u64,

    // Keywords
    Let,
    Print,
    Exit,
    TypeOf,
    TypeRef,
    Def,
    Return,

    // Operators
    Plus,
    Minus,
    Star,
    Slash,
    Assign,
    Equal,
    Dot,
    Arrow,
    Comma,

    // Punctuation
    Semicolon,
    LeftParen,
    RightParen,
    LeftCurly,
    RightCurly,

    // Special
    EndOfFile,
    Unknown
};

struct Token {
    TokenType type;
    std::string value;
};
