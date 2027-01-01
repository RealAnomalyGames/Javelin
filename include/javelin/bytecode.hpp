
#pragma once

#include <cstdint>

namespace javelin {

inline constexpr char BYTECODE_MAGIC[8] = {
    'J', 'V', 'E', 'L', 'B', 'C', '0', '1'
};

enum class OpCode : std::uint8_t {
    Halt = 0,
    PrintString = 1
};

}
