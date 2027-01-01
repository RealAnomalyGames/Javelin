
#pragma once

#include <string>
#include <vector>

namespace javelin {

struct Statement {
    std::string output;
};

struct Program {
    std::vector<Statement> statements;
};

}
