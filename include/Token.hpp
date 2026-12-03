#pragma once

#include <string>

enum class TokenType {
    // Literals and identifiers
    Integer,
    Identifier,
    String,
    Float,

    // Keywords
    Let,
    Print,
    Exit,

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