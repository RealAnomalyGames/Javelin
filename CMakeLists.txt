
cmake_minimum_required(VERSION 3.16)

project(Javelin
    VERSION 0.1.0
    DESCRIPTION "Javelin Programming Language"
    LANGUAGES CXX
)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY
        "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    )
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(javelin_core
    src/lexer.cpp
    src/parser.cpp
    src/interpreter.cpp
    src/compiler.cpp
)

target_include_directories(javelin_core
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(javelin
    app/interpreter_main.cpp
)

target_link_libraries(javelin PRIVATE javelin_core)

add_executable(javelinc
    app/compiler_main.cpp
)

target_link_libraries(javelinc PRIVATE javelin_core)

if(MSVC)
    target_compile_options(javelin_core PRIVATE /W4)
    target_compile_options(javelin PRIVATE /W4)
    target_compile_options(javelinc PRIVATE /W4)
else()
    target_compile_options(javelin_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(javelin PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(javelinc PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS javelin javelinc
    RUNTIME DESTINATION bin
)
