
#include "javelin/parser.hpp"

#include <stdexcept>

namespace javelin {

Parser::Parser(const std::vector<Token>& tokens)
    : tokens(tokens) {}

const Token& Parser::current() const {
    return tokens[position];
}

const Token& Parser::advance() {
    const Token& token = current();

    if (!check(TokenType::EndOfFile)) {
        position++;
    }

    return token;
}

bool Parser::check(TokenType type) const {
    return current().type == type;
}

bool Parser::checkIdentifier(const std::string& value) const {
    return check(TokenType::Identifier) &&
           current().value == value;
}

const Token& Parser::consume(
    TokenType type,
    const std::string& message
) {
    if (!check(type)) {
        error(message);
    }

    return advance();
}

const Token& Parser::consumeIdentifier(
    const std::string& value,
    const std::string& message
) {
    if (!checkIdentifier(value)) {
        error(message);
    }

    return advance();
}

[[noreturn]] void Parser::error(
    const std::string& message
) const {
    throw std::runtime_error(
        "Parser error at line " +
        std::to_string(current().line) +
        ", column " +
        std::to_string(current().column) +
        ": " + message
    );
}

Statement Parser::parseStatement() {
    consumeIdentifier(
        "console",
        "Expected 'console'."
    );

    consume(
        TokenType::Dot,
        "Expected '.' after 'console'."
    );

    consumeIdentifier(
        "out",
        "Expected 'out' after 'console.'."
    );

    consume(
        TokenType::LeftParen,
        "Expected '(' after 'console.out'."
    );

    const Token& value = consume(
        TokenType::String,
        "Expected a string inside console.out()."
    );

    std::string output = value.value;

    consume(
        TokenType::RightParen,
        "Expected ')' after the string."
    );

    consume(
        TokenType::Semicolon,
        "Expected ';' after console.out()."
    );

    return {output};
}

Program Parser::parse() {
    consumeIdentifier(
        "fnc",
        "Expected 'fnc' declaration."
    );

    consumeIdentifier(
        "main",
        "Expected 'main' as the entry point."
    );

    consume(
        TokenType::LeftParen,
        "Expected '(' after main."
    );

    consume(
        TokenType::RightParen,
        "Expected ')' after main's parameters."
    );

    consume(
        TokenType::LeftBrace,
        "Expected '{' to begin main."
    );

    Program program;

    while (!check(TokenType::RightBrace) &&
           !check(TokenType::EndOfFile)) {
        program.statements.push_back(parseStatement());
    }

    consume(
        TokenType::RightBrace,
        "Expected '}' to close main."
    );

    consume(
        TokenType::EndOfFile,
        "Unexpected content after main."
    );

    return program;
}

}
