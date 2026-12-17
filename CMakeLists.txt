cmake_minimum_required(VERSION 3.20)

project(Rabil LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Tell CMake where to find LLVM's package configuration. The Windows LLVM
# package on this machine references optional Zlib/zstd CMake targets that
# are not installed, so omit those imported targets and link the installed
# LLVM libraries by name below. Other platforms keep the normal LLVM targets.
if(WIN32)
    set(LLVM_OMIT_EXPORTS_FROM_CONFIG ON)
endif()
find_package(LLVM REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")

add_executable(rabil
    src/main.cpp
    src/Lexer.cpp
    src/Parser.cpp
    # Each .cpp is compiled and linked into the rabil executable.
    src/IRGeneration/IRGenerator.cpp
    src/IRGeneration/expressions.cpp
    src/IRGeneration/statements.cpp
    src/IRGeneration/controlFlow.cpp
)

target_include_directories(rabil SYSTEM PRIVATE
    ${LLVM_INCLUDE_DIRS}
)

target_include_directories(rabil PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(rabil PRIVATE
    ${LLVM_DEFINITIONS}
)

# LLVM_COMPONENTS names the pieces of LLVM used by IRGenerator.cpp.
# llvm_map_components_to_libnames converts these names to linkable libraries.
llvm_map_components_to_libnames(
    LLVM_LIBRARIES
    Core
    Support
    Remarks
    BitstreamReader
    BinaryFormat
    TargetParser
    Demangle
)
# Tell the linker where LLVM's .lib/.a files are stored, then link them.
target_link_directories(rabil PRIVATE ${LLVM_LIBRARY_DIRS})
target_link_libraries(rabil PRIVATE ${LLVM_LIBRARIES})

if(WIN32)
    # These are operating-system libraries required by this Windows LLVM
    # distribution's Support library. They are intentionally Windows-only.
    target_link_libraries(rabil PRIVATE
        psapi
        shell32
        ole32
        uuid
        advapi32
        ws2_32
        ntdll
    )
endif()
