#include "javelin/interpreter.hpp"
#include "javelin/bytecode.hpp"

#include <algorithm>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace javelin {

namespace {

struct RuntimeValue {
    ValueType type;
    std::string value;
};

struct Variable {
    RuntimeValue value;
    bool isConstant = false;
};

using VariableMap = std::unordered_map<std::string, Variable>;

std::string typeName(ValueType type) {
    switch (type) {
        case ValueType::Integer: return "%d";
        case ValueType::Float: return "%f";
        case ValueType::Double: return "%lf";
        case ValueType::String: return "%s";
        case ValueType::Boolean: return "%b";
        case ValueType::Character: return "%c";
    }

    throw std::runtime_error("Unknown runtime type.");
}

ValueType decodeType(std::uint8_t type) {
    if (type < 1 || type > 6) {
        throw std::runtime_error("Invalid bytecode value type.");
    }

    return static_cast<ValueType>(type);
}

std::uint32_t readUInt32(std::istream& input) {
    std::uint32_t value = 0;

    for (int i = 0; i < 4; ++i) {
        int byte = input.get();

        if (byte == std::char_traits<char>::eof()) {
            throw std::runtime_error("Unexpected end of bytecode.");
        }

        value |=
            static_cast<std::uint32_t>(
                static_cast<unsigned char>(byte)
            ) << (i * 8);
    }

    return value;
}

std::string readString(std::istream& input) {
    std::uint32_t length = readUInt32(input);

    if (length > 16 * 1024 * 1024) {
        throw std::runtime_error(
            "Bytecode string exceeds the maximum allowed size."
        );
    }

    std::string value(length, '\0');

    if (length > 0) {
        input.read(
            &value[0],
            static_cast<std::streamsize>(length)
        );

        if (!input) {
            throw std::runtime_error(
                "Incomplete string in bytecode."
            );
        }
    }

    return value;
}

void requireCompatible(
    const RuntimeValue& value,
    ValueType expected
) {
    if (value.type != expected) {
        throw std::runtime_error(
            "Type mismatch. Expected " +
            typeName(expected) +
            ", received " +
            typeName(value.type) +
            "."
        );
    }
}

RuntimeValue evaluate(
    const std::shared_ptr<Expression>& expression,
    const VariableMap& variables
) {
    if (!expression) {
        throw std::runtime_error("Missing expression.");
    }

    switch (expression->type) {
        case ExpressionType::Literal:
            return {
                expression->valueType,
                expression->value
            };

        case ExpressionType::Variable: {
            auto found = variables.find(expression->value);

            if (found == variables.end()) {
                throw std::runtime_error(
                    "Undefined variable: " + expression->value
                );
            }

            return found->second.value;
        }

        case ExpressionType::TypeOf: {
            auto found = variables.find(expression->value);

            if (found == variables.end()) {
                throw std::runtime_error(
                    "Undefined variable: " + expression->value
                );
            }

            return {
                ValueType::String,
                typeName(found->second.value.type)
            };
        }

        case ExpressionType::Concatenate: {
            RuntimeValue left = evaluate(
                expression->left,
                variables
            );

            RuntimeValue right = evaluate(
                expression->right,
                variables
            );

            return {
                ValueType::String,
                left.value + right.value
            };
        }
    }

    throw std::runtime_error("Invalid expression.");
}

void declareVariable(
    VariableMap& variables,
    const std::string& name,
    const RuntimeValue& value,
    bool isConstant,
    const std::string& declaredType
) {
    if (variables.find(name) != variables.end()) {
        throw std::runtime_error(
            "Variable already declared: " + name
        );
    }

    RuntimeValue storedValue = value;

    if (!declaredType.empty()) {
        ValueType expected;

        if (declaredType == "%d") expected = ValueType::Integer;
        else if (declaredType == "%f") expected = ValueType::Float;
        else if (declaredType == "%lf") expected = ValueType::Double;
        else if (declaredType == "%s") expected = ValueType::String;
        else if (declaredType == "%b") expected = ValueType::Boolean;
        else if (declaredType == "%c") expected = ValueType::Character;
        else throw std::runtime_error("Unknown declared type.");

        requireCompatible(value, expected);
    }

    variables.emplace(
        name,
        Variable{storedValue, isConstant}
    );
}

void assignVariable(
    VariableMap& variables,
    const std::string& name,
    const RuntimeValue& value
) {
    auto found = variables.find(name);

    if (found == variables.end()) {
        variables.emplace(
            name,
            Variable{value, false}
        );

        return;
    }

    if (found->second.isConstant) {
        throw std::runtime_error(
            "Cannot modify constant: " + name
        );
    }

    requireCompatible(
        value,
        found->second.value.type
    );

    found->second.value = value;
}

void writeUInt32(
    std::istream& input,
    std::uint32_t& value
) {
    value = readUInt32(input);
}

}

void Interpreter::execute(const Program& program) {
    VariableMap variables;

    for (const Statement& statement : program.statements) {
        RuntimeValue value = evaluate(
            statement.expression,
            variables
        );

        switch (statement.type) {
            case StatementType::Print:
                std::cout << value.value << '\n';
                break;

            case StatementType::Declare:
                declareVariable(
                    variables,
                    statement.name,
                    value,
                    statement.isConstant,
                    statement.declaredType
                );
                break;

            case StatementType::Assign:
                assignVariable(
                    variables,
                    statement.name,
                    value
                );
                break;
        }
    }
}

void Interpreter::executeBytecode(
    const std::string& filename
) {
    std::ifstream input(filename, std::ios::binary);

    if (!input) {
        throw std::runtime_error(
            "Unable to open bytecode file: " + filename
        );
    }

    executeBytecodeStream(input);
}

void Interpreter::executeBytecodeStream(
    std::istream& input
) {
    char magic[8];

    input.read(magic, sizeof(magic));

    if (!input ||
        !std::equal(magic, magic + 8, BYTECODE_MAGIC)) {
        throw std::runtime_error(
            "Invalid Javelin bytecode file or unsupported bytecode version."
        );
    }

    VariableMap variables;
    std::vector<RuntimeValue> stack;

    auto pop = [&]() -> RuntimeValue {
        if (stack.empty()) {
            throw std::runtime_error(
                "Bytecode stack underflow."
            );
        }

        RuntimeValue value = stack.back();
        stack.pop_back();

        return value;
    };

    bool halted = false;

    while (!halted) {
        int rawOpcode = input.get();

        if (rawOpcode == std::char_traits<char>::eof()) {
            throw std::runtime_error(
                "Bytecode ended without a halt instruction."
            );
        }

        OpCode opcode = static_cast<OpCode>(
            static_cast<std::uint8_t>(rawOpcode)
        );

        switch (opcode) {
            case OpCode::PushLiteral: {
                int rawType = input.get();

                if (rawType == std::char_traits<char>::eof()) {
                    throw std::runtime_error(
                        "Incomplete literal instruction."
                    );
                }

                ValueType type = decodeType(
                    static_cast<std::uint8_t>(rawType)
                );

                stack.push_back({
                    type,
                    readString(input)
                });

                break;
            }

            case OpCode::LoadVariable: {
                std::string name = readString(input);

                auto found = variables.find(name);

                if (found == variables.end()) {
                    throw std::runtime_error(
                        "Undefined variable: " + name
                    );
                }

                stack.push_back(found->second.value);
                break;
            }

            case OpCode::TypeOf: {
                RuntimeValue value = pop();

                stack.push_back({
                    ValueType::String,
                    typeName(value.type)
                });

                break;
            }

            case OpCode::Concatenate: {
                RuntimeValue right = pop();
                RuntimeValue left = pop();

                stack.push_back({
                    ValueType::String,
                    left.value + right.value
                });

                break;
            }

            case OpCode::Declare: {
                std::string name = readString(input);

                int constantFlag = input.get();
                int typeFlag = input.get();

                if (constantFlag == std::char_traits<char>::eof() ||
                    typeFlag == std::char_traits<char>::eof()) {
                    throw std::runtime_error(
                        "Incomplete declaration instruction."
                    );
                }

                RuntimeValue value = pop();

                std::string declaredType;

                if (typeFlag != 0) {
                    declaredType = typeName(
                        decodeType(static_cast<std::uint8_t>(typeFlag))
                    );
                }

                declareVariable(
                    variables,
                    name,
                    value,
                    constantFlag != 0,
                    declaredType
                );

                break;
            }

            case OpCode::Assign: {
                std::string name = readString(input);
                RuntimeValue value = pop();

                assignVariable(
                    variables,
                    name,
                    value
                );

                break;
            }

            case OpCode::Print: {
                RuntimeValue value = pop();
                std::cout << value.value << '\n';
                break;
            }

            case OpCode::Halt:
                halted = true;
                break;

            default:
                throw std::runtime_error(
                    "Unknown bytecode instruction."
                );
        }
    }

    if (!stack.empty()) {
        throw std::runtime_error(
            "Bytecode finished with an invalid stack state."
        );
    }

    if (input.peek() != std::char_traits<char>::eof()) {
        throw std::runtime_error(
            "Unexpected data after bytecode halt instruction."
        );
    }
}

}
