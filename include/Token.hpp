#pragma once

#include <string>

enum class TokenType {
    // Literals and identifiers
    Integer,
    Identifier,
    String,

    // Keywords
    Let,
    Print,

    // Operators
    Plus,
    Minus,
    Star,
    Slash,
    Equal,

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