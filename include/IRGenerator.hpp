#pragma once

// std::string is the C++ type used to return the generated IR text.
#include <string>

// Program is defined in AST.hpp. A forward declaration is enough here because
// this header only mentions Program by reference; it does not need to know the
// fields inside Program. This also keeps LLVM/AST implementation details out
// of files that only call this function.
class Program;

// The generator accepts the AST root as a const reference:
//   - "const" promises not to modify the caller's Program.
//   - "&" avoids copying the whole tree.
// It returns textual LLVM Intermediate Representation (IR). For example,
// main.cpp can print that string, or a later driver can write it to a .ll file.
std::string generateLLVMIR(const Program& program);
