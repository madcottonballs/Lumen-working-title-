Lumen is the working title for this project. 
Development started on December 1st, 2026. 
This is an LLVM compiler written in C++.

How to compile:
    From the Lumen top directory, call "cmake --build build"
    
How to run:
    The syntax to test during development is ".\build\Debug\lumen.exe (filename)"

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