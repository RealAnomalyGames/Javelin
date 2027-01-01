
#include "javelin/lexer.hpp"

#include <cctype>
#include <stdexcept>

namespace javelin {

Lexer::Lexer(const std::string& source)
    : source(source) {}

bool Lexer::isAtEnd() const {
    return position >= source.size();
}

char Lexer::current() const {
    if (isAtEnd()) {
        return '\0';
    }

    return source[position];
}

char Lexer::advance() {
    char character = source[position++];

    if (character == '\n') {
        line++;
        column = 1;
    } else {
        column++;
    }

    return character;
}

void Lexer::skipWhitespace() {
    while (!isAtEnd() &&
           std::isspace(static_cast<unsigned char>(current()))) {
        advance();
    }
}

void Lexer::skipComment() {
    while (!isAtEnd() && current() != '\n') {
        advance();
    }
}

Token Lexer::makeToken(
    TokenType type,
    const std::string& value,
    int tokenLine,
    int tokenColumn
) {
    return {type, value, tokenLine, tokenColumn};
}

Token Lexer::readIdentifier() {
    int tokenLine = line;
    int tokenColumn = column;

    std::string value;

    while (!isAtEnd()) {
        char character = current();

        if (!std::isalnum(static_cast<unsigned char>(character)) &&
            character != '_') {
            break;
        }

        value += advance();
    }

    return makeToken(
        TokenType::Identifier,
        value,
        tokenLine,
        tokenColumn
    );
}

Token Lexer::readString() {
    int tokenLine = line;
    int tokenColumn = column;

    advance();

    std::string value;

    while (!isAtEnd() && current() != '"') {
        if (current() == '\n' || current() == '\r') {
            error("Unterminated string literal.");
        }

        value += advance();
    }

    if (isAtEnd()) {
        error("Unterminated string literal.");
    }

    advance();

    return makeToken(
        TokenType::String,
        value,
        tokenLine,
        tokenColumn
    );
}

[[noreturn]] void Lexer::error(
    const std::string& message
) const {
    throw std::runtime_error(
        "Lexer error at line " +
        std::to_string(line) +
        ", column " +
        std::to_string(column) +
        ": " + message
    );
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;

    while (!isAtEnd()) {
        skipWhitespace();

        if (isAtEnd()) {
            break;
        }

        int tokenLine = line;
        int tokenColumn = column;

        char character = current();

        if (character == '/' &&
            position + 1 < source.size() &&
            source[position + 1] == '/') {
            advance();
            advance();
            skipComment();
            continue;
        }

        if (std::isalpha(static_cast<unsigned char>(character)) ||
            character == '_') {
            tokens.push_back(readIdentifier());
            continue;
        }

        if (character == '"') {
            tokens.push_back(readString());
            continue;
        }

        switch (character) {
            case '(':
                advance();
                tokens.push_back(makeToken(
                    TokenType::LeftParen, "(", tokenLine, tokenColumn
                ));
                break;

            case ')':
                advance();
                tokens.push_back(makeToken(
                    TokenType::RightParen, ")", tokenLine, tokenColumn
                ));
                break;

            case '{':
                advance();
                tokens.push_back(makeToken(
                    TokenType::LeftBrace, "{", tokenLine, tokenColumn
                ));
                break;

            case '}':
                advance();
                tokens.push_back(makeToken(
                    TokenType::RightBrace, "}", tokenLine, tokenColumn
                ));
                break;

            case '.':
                advance();
                tokens.push_back(makeToken(
                    TokenType::Dot, ".", tokenLine, tokenColumn
                ));
                break;

            case ';':
                advance();
                tokens.push_back(makeToken(
                    TokenType::Semicolon, ";", tokenLine, tokenColumn
                ));
                break;

            default:
                error(
                    "Unexpected character '" +
                    std::string(1, character) + "'."
                );
        }
    }

    tokens.push_back(makeToken(
        TokenType::EndOfFile,
        "",
        line,
        column
    ));

    return tokens;
}

}
