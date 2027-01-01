#pragma once

#include "javelin/token.hpp"

#include <string>
#include <vector>

namespace javelin {

class Lexer {
public:
    explicit Lexer(const std::string& source);

    std::vector<Token> tokenize();

private:
    const std::string& source;

    std::size_t position = 0;
    int line = 1;
    int column = 1;

    bool isAtEnd() const;
    char current() const;
    char advance();

    void skipWhitespace();
    void skipComment();

    Token makeToken(
        TokenType type,
        const std::string& value,
        int tokenLine,
        int tokenColumn
    );

    Token readIdentifier();
    Token readString();
    Token readCharacter();
    Token readNumber();

    [[noreturn]] void error(const std::string& message) const;
};

}
