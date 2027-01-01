#include "javelin/interpreter.hpp"
#include "javelin/bytecode.hpp"

#include <algorithm>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <cstdint>
#include <limits>

namespace javelin {

namespace {

std::uint32_t readUInt32(std::istream& input) {
    std::uint32_t value = 0;

    for (int i = 0; i < 4; ++i) {
        int byte = input.get();

        if (byte == std::char_traits<char>::eof()) {
            throw std::runtime_error(
                "Unexpected end of bytecode."
            );
        }

        value |=
            static_cast<std::uint32_t>(
                static_cast<unsigned char>(byte)
            ) << (i * 8);
    }

    return value;
}

}

void Interpreter::execute(const Program& program) {
    for (const Statement& statement : program.statements) {
        std::cout << statement.output << '\n';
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
        !std::equal(
            magic,
            magic + 8,
            BYTECODE_MAGIC
        )) {
        throw std::runtime_error(
            "Invalid Javelin bytecode file."
        );
    }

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
            case OpCode::PrintString: {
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

                std::cout << value << '\n';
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

    if (input.peek() != std::char_traits<char>::eof()) {
        throw std::runtime_error(
            "Unexpected data after bytecode halt instruction."
        );
    }
}

}
