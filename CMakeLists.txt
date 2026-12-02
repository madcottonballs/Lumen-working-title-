cmake_minimum_required(VERSION 3.20)

project(Lumen LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(LLVM REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")

add_executable(lumen
    src/main.cpp
    src/Lexer.cpp
    src/Parser.cpp
)

target_include_directories(lumen SYSTEM PRIVATE
    ${LLVM_INCLUDE_DIRS}
)

target_include_directories(lumen PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(lumen PRIVATE
    ${LLVM_DEFINITIONS}
)