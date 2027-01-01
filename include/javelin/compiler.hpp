
#pragma once

#include "javelin/ast.hpp"

#include <string>

namespace javelin {

class Compiler {
public:
    void compile(
        const Program& program,
        const std::string& outputFilename
    );

};

}
