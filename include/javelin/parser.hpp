
#pragma once

#include "javelin/ast.hpp"
#include "javelin/token.hpp"

#include <vector>
#include <string>

namespace javelin {

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens);

    Program parse();

private:
    const std::vector<Token>& tokens;
    std::size_t position = 0;

    const Token& current() const;
    const Token& advance();

    bool check(TokenType type) const;
    bool checkIdentifier(const std::string& value) const;

    const Token& consume(TokenType type, const std::string& message);
    const Token& consumeIdentifier(
        const std::string& value,
        const std::string& message
    );

    Statement parseStatement();

    [[noreturn]] void error(const std::string& message) const;
};

}
