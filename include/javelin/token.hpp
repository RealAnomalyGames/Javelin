
#pragma once

#include <string>

namespace javelin {

enum class TokenType {
    Identifier,
    String,

    LeftParen,
    RightParen,
    LeftBrace,
    RightBrace,

    Dot,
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
