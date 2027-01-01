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

ValueType Parser::parseType(const std::string& type) {
    if (type == "%d") return ValueType::Integer;
    if (type == "%f") return ValueType::Float;
    if (type == "%lf") return ValueType::Double;
    if (type == "%s") return ValueType::String;
    if (type == "%b") return ValueType::Boolean;
    if (type == "%c") return ValueType::Character;

    error("Unknown variable type.");
}

Statement Parser::parsePrint() {
    consumeIdentifier("console", "Expected 'console'.");

    consume(TokenType::Dot, "Expected '.' after 'console'.");

    consumeIdentifier("out", "Expected 'out' after 'console.'.");

    consume(
        TokenType::LeftParen,
        "Expected '(' after 'console.out'."
    );

    auto expression = parseExpression();

    consume(
        TokenType::RightParen,
        "Expected ')' after console.out expression."
    );

    consume(
        TokenType::Semicolon,
        "Expected ';' after console.out."
    );

    Statement statement;
    statement.type = StatementType::Print;
    statement.expression = expression;

    return statement;
}

Statement Parser::parseVariable(bool isConstant) {
    Statement statement;

    statement.type = StatementType::Declare;
    statement.isConstant = isConstant;

    if (isConstant) {
        consumeIdentifier(
            "const",
            "Expected 'const'."
        );
    }

    const Token& name = consume(
        TokenType::Identifier,
        "Expected a variable name."
    );

    statement.name = name.value;

    if (check(TokenType::Colon)) {
        advance();

        const Token& type = consume(
            TokenType::TypeSpecifier,
            "Expected a valid type specifier."
        );

        statement.declaredType = type.value;
    }

    consume(
        TokenType::Equals,
        "Expected '=' in variable declaration."
    );

    statement.expression = parseExpression();

    consume(
        TokenType::Semicolon,
        "Expected ';' after variable declaration."
    );

    return statement;
}

std::shared_ptr<Expression> Parser::parsePrimary() {
    auto expression = std::make_shared<Expression>();

    if (check(TokenType::String)) {
        const Token& token = advance();

        expression->type = ExpressionType::Literal;
        expression->valueType = ValueType::String;
        expression->value = token.value;

        return expression;
    }

    if (check(TokenType::Character)) {
        const Token& token = advance();

        expression->type = ExpressionType::Literal;
        expression->valueType = ValueType::Character;
        expression->value = token.value;

        return expression;
    }

    if (check(TokenType::Number)) {
        const Token& token = advance();

        expression->type = ExpressionType::Literal;
        expression->value = token.value;

        if (!token.value.empty() && token.value.back() == 'f') {
            expression->valueType = ValueType::Float;
        } else if (token.value.find('.') != std::string::npos) {
            expression->valueType = ValueType::Double;
        } else {
            expression->valueType = ValueType::Integer;
        }

        return expression;
    }

    if (checkIdentifier("true") || checkIdentifier("false")) {
        const Token& token = advance();

        expression->type = ExpressionType::Literal;
        expression->valueType = ValueType::Boolean;
        expression->value = token.value;

        return expression;
    }

    if (checkIdentifier("type")) {
        advance();

        consume(
            TokenType::LeftParen,
            "Expected '(' after type."
        );

        const Token& name = consume(
            TokenType::Identifier,
            "Expected a variable name inside type()."
        );

        consume(
            TokenType::RightParen,
            "Expected ')' after type argument."
        );

        expression->type = ExpressionType::TypeOf;
        expression->value = name.value;

        return expression;
    }

    if (check(TokenType::Identifier)) {
        const Token& name = advance();

        expression->type = ExpressionType::Variable;
        expression->value = name.value;

        return expression;
    }

    error("Expected a value or expression.");
}

std::shared_ptr<Expression> Parser::parseExpression() {
    auto expression = parsePrimary();

    while (check(TokenType::DotDot)) {
        advance();

        auto right = parsePrimary();

        auto combined = std::make_shared<Expression>();

        combined->type = ExpressionType::Concatenate;
        combined->left = expression;
        combined->right = right;

        expression = combined;
    }

    return expression;
}

Statement Parser::parseStatement() {
    if (checkIdentifier("console")) {
        return parsePrint();
    }

    if (checkIdentifier("const")) {
        return parseVariable(true);
    }

    if (!check(TokenType::Identifier)) {
        error("Expected a statement.");
    }

    if (position + 1 < tokens.size() &&
        tokens[position + 1].type == TokenType::Colon) {
        return parseVariable(false);
    }

    const Token& name = advance();

    consume(
        TokenType::Equals,
        "Expected '=' after variable name."
    );

    Statement statement;

    statement.type = StatementType::Assign;
    statement.name = name.value;
    statement.expression = parseExpression();

    consume(
        TokenType::Semicolon,
        "Expected ';' after assignment."
    );

    return statement;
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
