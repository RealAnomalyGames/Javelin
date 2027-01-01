
#include "javelin/lexer.hpp"
#include "javelin/parser.hpp"
#include "javelin/interpreter.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <stdexcept>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr
            << "Javelin Interpreter 0.1.0\n"
            << "Usage: javelin <file.jve|file.jbc>\n";

        return 1;
    }

    try {
        std::filesystem::path filename(argv[1]);

        if (!std::filesystem::exists(filename)) {
            throw std::runtime_error(
                "File does not exist: " + filename.string()
            );
        }

        javelin::Interpreter interpreter;

        if (filename.extension() == ".jbc") {
            interpreter.executeBytecode(filename.string());
        } else if (filename.extension() == ".jve") {
            std::ifstream file(filename);

            if (!file) {
                throw std::runtime_error(
                    "Unable to open source file."
                );
            }

            std::stringstream buffer;
            buffer << file.rdbuf();

            std::string source = buffer.str();

            javelin::Lexer lexer(source);
            auto tokens = lexer.tokenize();

            javelin::Parser parser(tokens);
            javelin::Program program = parser.parse();

            interpreter.execute(program);
        } else {
            throw std::runtime_error(
                "Unsupported file extension. Expected .jve or .jbc."
            );
        }

    } catch (const std::exception& exception) {
        std::cerr << "Javelin: " << exception.what() << '\n';
        return 1;
    }

    return 0;
}
