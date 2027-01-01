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
    return isAtEnd() ? '\0' : source[position];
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

Token Lexer::readCharacter() {
    int tokenLine = line;
    int tokenColumn = column;

    advance();

    if (isAtEnd() || current() == '\'' ||
        current() == '\n' || current() == '\r') {
        error("Invalid character literal.");
    }

    std::string value;
    value += advance();

    if (isAtEnd() || current() != '\'') {
        error("Character literals must contain exactly one character.");
    }

    advance();

    return makeToken(
        TokenType::Character,
        value,
        tokenLine,
        tokenColumn
    );
}

Token Lexer::readNumber() {
    int tokenLine = line;
    int tokenColumn = column;

    std::string value;
    bool hasDecimal = false;

    while (!isAtEnd() &&
           std::isdigit(static_cast<unsigned char>(current()))) {
        value += advance();
    }

    if (!isAtEnd() && current() == '.' &&
        position + 1 < source.size() &&
        std::isdigit(static_cast<unsigned char>(source[position + 1]))) {

        hasDecimal = true;
        value += advance();

        while (!isAtEnd() &&
               std::isdigit(static_cast<unsigned char>(current()))) {
            value += advance();
        }
    }

    if (hasDecimal && !isAtEnd() && current() == 'f') {
        value += advance();
    }

    return makeToken(
        TokenType::Number,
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

        if (std::isdigit(static_cast<unsigned char>(character))) {
            tokens.push_back(readNumber());
            continue;
        }

        if (character == '"') {
            tokens.push_back(readString());
            continue;
        }

        if (character == '\'') {
            tokens.push_back(readCharacter());
            continue;
        }

        if (character == '%') {
            advance();

            std::string type;

            if (!isAtEnd() && current() == 'l') {
                type += advance();

                if (isAtEnd() || current() != 'f') {
                    error("Invalid type specifier.");
                }

                type += advance();
            } else if (!isAtEnd()) {
                type += advance();
            } else {
                error("Incomplete type specifier.");
            }

            if (type != "d" && type != "f" &&
                type != "lf" && type != "s" &&
                type != "b" && type != "c") {
                error("Unknown type specifier.");
            }

            tokens.push_back(makeToken(
                TokenType::TypeSpecifier,
                "%" + type,
                tokenLine,
                tokenColumn
            ));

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

                if (!isAtEnd() && current() == '.') {
                    advance();
                    tokens.push_back(makeToken(
                        TokenType::DotDot, "..", tokenLine, tokenColumn
                    ));
                } else {
                    tokens.push_back(makeToken(
                        TokenType::Dot, ".", tokenLine, tokenColumn
                    ));
                }
                break;

            case ':':
                advance();
                tokens.push_back(makeToken(
                    TokenType::Colon, ":", tokenLine, tokenColumn
                ));
                break;

            case '=':
                advance();
                tokens.push_back(makeToken(
                    TokenType::Equals, "=", tokenLine, tokenColumn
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
