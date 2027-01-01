
#pragma once

#include <cstdint>

namespace javelin {

inline constexpr char BYTECODE_MAGIC[8] = {
    'J', 'V', 'E', 'L', 'B', 'C', '0', '2'
};

enum class OpCode : std::uint8_t {
    Halt = 0,
    PushLiteral = 1,
    LoadVariable = 2,
    TypeOf = 3,
    Concatenate = 4,
    Declare = 5,
    Assign = 6,
    Print = 7
};

}
