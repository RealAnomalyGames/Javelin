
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
        if (statement.output.size() >
            std::numeric_limits<std::uint32_t>::max()) {
            throw std::runtime_error(
                "String is too large to compile."
            );
        }

        output.put(
            static_cast<char>(OpCode::PrintString)
        );

        writeUInt32(
            output,
            static_cast<std::uint32_t>(
                statement.output.size()
            )
        );

        output.write(
            statement.output.data(),
            static_cast<std::streamsize>(
                statement.output.size()
            )
        );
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
