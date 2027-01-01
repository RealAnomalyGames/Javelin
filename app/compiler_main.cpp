
#include "javelin/lexer.hpp"
#include "javelin/parser.hpp"
#include "javelin/compiler.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <stdexcept>

int main(int argc, char* argv[]) {
    if (argc != 2 && argc != 4) {
        std::cerr
            << "Javelin Compiler 0.1.0\n"
            << "Usage: javelinc <file.jve> [-o output.jbc]\n";

        return 1;
    }

    try {
        std::filesystem::path inputFilename(argv[1]);

        if (inputFilename.extension() != ".jve") {
            throw std::runtime_error(
                "Compiler input must have a .jve extension."
            );
        }

        std::filesystem::path outputFilename =
            inputFilename;

        outputFilename.replace_extension(".jbc");

        if (argc == 4) {
            if (std::string(argv[2]) != "-o") {
                throw std::runtime_error(
                    "Expected -o before the output filename."
                );
            }

            outputFilename = argv[3];

            if (outputFilename.extension() != ".jbc") {
                throw std::runtime_error(
                    "Compiler output must have a .jbc extension."
                );
            }
        }

        if (!std::filesystem::exists(inputFilename)) {
            throw std::runtime_error(
                "Input file does not exist: " +
                inputFilename.string()
            );
        }

        std::ifstream file(inputFilename);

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

        javelin::Compiler compiler;

        compiler.compile(
            program,
            outputFilename.string()
        );

        std::cout
            << "Compilation successful: "
            << outputFilename.string()
            << '\n';

    } catch (const std::exception& exception) {
        std::cerr << "Javelin Compiler: "
                  << exception.what() << '\n';

        return 1;
    }

    return 0;
}
