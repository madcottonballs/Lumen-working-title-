Lumen is the working title for this project. 
Development started on December 1st, 2026. 
This is an LLVM compiler written in C++.

How to compile Lumen compiler:
    From the Lumen top directory, call "cmake --build build"
    
How to compile Lumen files:
    The syntax to test during development is ".\build\Debug\lumen.exe --emit-exe (origin filename).lum (output filename).exe"

To toggle inline suggestions, go to View > command palatte > search "inline suggestions"

Need to implement:
    **Booleans**

LLVM IR generation:
    Build with "cmake --build build --config Debug"
    Generate IR with ".\build\Debug\lumen.exe --emit-ir (filename)"

    By default, this writes a .ll file beside the source file. For example:
        ".\build\Debug\lumen.exe --emit-ir .\tests\asttest.lum"
        creates ".\tests\asttest.ll"
    To choose a different output path, add it after the source filename:
        ".\build\Debug\lumen.exe --emit-ir .\tests\asttest.lum output.ll"
    To print IR in the terminal instead, use "-" as the output path:
        ".\build\Debug\lumen.exe --emit-ir .\tests\asttest.lum -"
    This first backend supports integer and floating-point arithmetic,
    immutable let declarations, printing numbers and strings, and exit(...).

LLVM IR notes:
    store [type] [origin], ptr [dest], align [size divisible by]

quick debug commands:

cmake --build build (compiles the compiler)
.\build\Debug\lumen.exe --emit-exe "tests/asttest.lum" "tests/asttest.exe" (uses Lumen compiler to compile a test program to an exe)
.\build\Debug\lumen.exe --emit-ir "tests/asttest.lum" "tests/asttest.ll" (uses Lumen compiler to compile a test program to the llvm ir)
.\tests/asttest.exe (runs the generated test exe)

Arithmatic between integers and floats is valid. Weakly typed.