#pragma once

#include <memory>
#include <string>
#include <vector>

namespace javelin {

enum class ValueType {
    Integer = 1,
    Float = 2,
    Double = 3,
    String = 4,
    Boolean = 5,
    Character = 6
};

enum class ExpressionType {
    Literal,
    Variable,
    TypeOf,
    Concatenate
};

struct Expression {
    ExpressionType type = ExpressionType::Literal;
    ValueType valueType = ValueType::String;
    std::string value;

    std::shared_ptr<Expression> left;
    std::shared_ptr<Expression> right;
};

enum class StatementType {
    Print,
    Declare,
    Assign
};

struct Statement {
    StatementType type = StatementType::Print;

    std::string name;
    std::string declaredType;

    bool isConstant = false;

    std::shared_ptr<Expression> expression;
};

struct Program {
    std::vector<Statement> statements;
};

}
