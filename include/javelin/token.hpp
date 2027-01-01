#pragma once

#include <string>

namespace javelin {

enum class TokenType {
    Identifier,
    String,
    Number,
    Character,

    LeftParen,
    RightParen,
    LeftBrace,
    RightBrace,

    Dot,
    DotDot,
    Colon,
    Equal,
    Percent,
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
