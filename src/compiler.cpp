#include "javelin/compiler.hpp"
#include "javelin/bytecode.hpp"

#include <fstream>
#include <stdexcept>
#include <cstdint>
#include <limits>

namespace javelin {

namespace {

void writeUInt32(
    std::ostream& output,
    std::uint32_t value
) {
    for (int i = 0; i < 4; ++i) {
        output.put(
            static_cast<char>((value >> (i * 8)) & 0xFF)
        );
    }
}

void writeString(
    std::ostream& output,
    const std::string& value
) {
    if (value.size() >
        std::numeric_limits<std::uint32_t>::max()) {
        throw std::runtime_error(
            "String is too large to compile."
        );
    }

    writeUInt32(
        output,
        static_cast<std::uint32_t>(value.size())
    );

    output.write(
        value.data(),
        static_cast<std::streamsize>(value.size())
    );
}

std::uint8_t encodeType(ValueType type) {
    return static_cast<std::uint8_t>(type);
}

std::uint8_t encodeDeclaredType(const std::string& type) {
    if (type.empty()) return 0;
    if (type == "%d") return encodeType(ValueType::Integer);
    if (type == "%f") return encodeType(ValueType::Float);
    if (type == "%lf") return encodeType(ValueType::Double);
    if (type == "%s") return encodeType(ValueType::String);
    if (type == "%b") return encodeType(ValueType::Boolean);
    if (type == "%c") return encodeType(ValueType::Character);

    throw std::runtime_error(
        "Unknown declared variable type."
    );
}

void compileExpression(
    std::ostream& output,
    const std::shared_ptr<Expression>& expression
) {
    if (!expression) {
        throw std::runtime_error(
            "Cannot compile an empty expression."
        );
    }

    switch (expression->type) {
        case ExpressionType::Literal:
            output.put(
                static_cast<char>(OpCode::PushLiteral)
            );

            output.put(
                static_cast<char>(
                    encodeType(expression->valueType)
                )
            );

            writeString(output, expression->value);
            break;

        case ExpressionType::Variable:
            output.put(
                static_cast<char>(OpCode::LoadVariable)
            );

            writeString(output, expression->value);
            break;

        case ExpressionType::TypeOf:
            output.put(
                static_cast<char>(OpCode::LoadVariable)
            );

            writeString(output, expression->value);

            output.put(
                static_cast<char>(OpCode::TypeOf)
            );

            break;

        case ExpressionType::Concatenate:
            compileExpression(output, expression->left);
            compileExpression(output, expression->right);

            output.put(
                static_cast<char>(OpCode::Concatenate)
            );

            break;
    }
}

}

void Compiler::compile(
    const Program& program,
    const std::string& outputFilename
) {
    std::ofstream output(
        outputFilename,
        std::ios::binary
    );

    if (!output) {
        throw std::runtime_error(
            "Unable to create output file: " + outputFilename
        );
    }

    output.write(
        BYTECODE_MAGIC,
        sizeof(BYTECODE_MAGIC)
    );

    for (const Statement& statement : program.statements) {
        compileExpression(
            output,
            statement.expression
        );

        switch (statement.type) {
            case StatementType::Print:
                output.put(
                    static_cast<char>(OpCode::Print)
                );
                break;

            case StatementType::Declare:
                output.put(
                    static_cast<char>(OpCode::Declare)
                );

                writeString(output, statement.name);

                output.put(
                    static_cast<char>(
                        statement.isConstant ? 1 : 0
                    )
                );

                output.put(
                    static_cast<char>(
                        encodeDeclaredType(statement.declaredType)
                    )
                );

                break;

            case StatementType::Assign:
                output.put(
                    static_cast<char>(OpCode::Assign)
                );

                writeString(output, statement.name);
                break;
        }
    }

    output.put(
        static_cast<char>(OpCode::Halt)
    );

    if (!output) {
        throw std::runtime_error(
            "Failed while writing bytecode."
        );
    }
}

}
