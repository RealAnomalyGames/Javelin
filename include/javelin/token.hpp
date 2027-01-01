#pragma once

#include <string>

namespace javelin {

enum class TokenType {
    Identifier,
    String,
    Number,
    Character,
    TypeSpecifier,

    LeftParen,
    RightParen,
    LeftBrace,
    RightBrace,

    Dot,
    DotDot,
    Colon,
    Equals,
    Semicolon,

    EndOfFile
};

struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;
};

}
