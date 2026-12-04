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

    // Operators
    Plus,
    Minus,
    Star,
    Slash,
    Equal,
    Dot,

    // Punctuation
    Semicolon,
    LeftParen,
    RightParen,

    // Special
    EndOfFile,
    Unknown
};

struct Token {
    TokenType type;
    std::string value;
};