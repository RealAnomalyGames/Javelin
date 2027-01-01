
#pragma once

#include "javelin/ast.hpp"

#include <string>
#include <iosfwd>

namespace javelin {

class Interpreter {
public:
    void execute(const Program& program);
    void executeBytecode(const std::string& filename);

private:
    void executeBytecodeStream(std::istream& input);
};

}
