Rabil is the working title for this project. 
Development started on December 1st, 2026. 
This is an LLVM compiler written in C++.

How to compile Rabil compiler:
    From the Rabil top directory, call "cmake --build build"
    
How to compile Rabil files:
    The syntax to test during development is ".\build\Debug\rabil.exe --emit-exe (origin filename).rab (output filename).exe"

To toggle inline suggestions, go to View > command palatte > search "inline suggestions"

Need to implement:
    **Control flow**

LLVM IR generation:
    Build with "cmake --build build --config Debug"
    Generate IR with ".\build\Debug\rabil.exe --emit-ir (filename)"

    By default, this writes a .ll file beside the source file. For example:
        ".\build\Debug\rabil.exe --emit-ir .\tests\test.rab"
        creates ".\tests\test.ll"
    To choose a different output path, add it after the source filename:
        ".\build\Debug\rabil.exe --emit-ir .\tests\test.rab output.ll"
    To print IR in the terminal instead, use "-" as the output path:
        ".\build\Debug\rabil.exe --emit-ir .\tests\test.rab -"
    This first backend supports integer and floating-point arithmetic,
    immutable let declarations, printing numbers and strings, and exit(...).

LLVM IR notes:
    store [type] [origin], ptr [dest], align [size divisible by]

quick debug commands:

cmake --build build (compiles the compiler)
.\build\Debug\rabil.exe --emit-exe "tests/test.rab" "tests/test.exe" (uses Rabil compiler to compile a test program to an exe)
.\build\Debug\rabil.exe --emit-ir "tests/test.rab" "tests/test.ll" (uses Rabil compiler to compile a test program to the llvm ir)
.\tests/test.exe (runs the generated test exe)

Arithmatic between integers and floats is valid. Weakly typed.
Support for unsigned integers has been removed because they are not supported in LLVM IR. Use signed integers instead.

types:
    i8: 8-bit signed integer
    i16: 16-bit signed integer
    i32: 32-bit signed integer
    i64: 64-bit signed integer
    float: 64-bit decimal number
    bool: boolean value, true or false
    string: Characters stringed together
    typeRef: A reference to a type. Used for function arguments and return types.

statements:
    typeOf(|value|):
        Returns in string format the type of the value entered.
    print(|value|);
        Sends the value to the terminal.
        Returns the length of the value in characters.
        Returns a negative number if printing fails.
    let |name| = |value|;
        Creates a variable with the name specified and with the initial value given.
        The type is determined by the type of the value.
        Values are mutuable.
        Types are immutuable.
    |variable name| = |value|;
        Reassigns the value of an existing variable.
        The new value must match the type of the variable.
    exit(|integer|);
        Exits the program immediantly and reports the number entered as the exit code.
    return(|exit code|);
        Returns to the function caller the exit code entered.
        Exits a function.
    def |function name|(|type| |name|) -> |return type| {}
        Defines a function. Example: def add(i32 a, i32 b) -> i32 {}
        Arguments must specify their type.
    |function name|(|value|);
        Calls a function.
    input();
        Pauses program execution and awaits typed input from the command line where the program is being ran.
        Up to 256 characters can be stored.
    if |Bool| { |thenBlock| } else { |elseBlock| }
        If the Bool is true, execute the thenBlock. If not, execute the elseBlock.
        If-Else blocks cannot be chained. There is no "else if" statement. Use nested if-else statements instead.
    nop;
        Does nothing, equivalent to pass in Python.
    while |Bool| { |block| }
        While the Bool is true, execute the block. When the Bool is false, exit the loop.
    loop { |block| }
        UnconditionalLoop.
        Executes the block indefinitely until a break statement is reached.
    loop |identifer| { |block| }
        IterativeLoop.
        Executes the block indefinitely until a break statement is reached.
        The identifier is a new variable that is incremented by 1 each time the loop is executed. It starts at 0.
    loop |identifier|, |integer| times { |block| }
        SpecifiedLoop.
        Executes the block the number of times specified by the integer.
        The identifier is a new variable that is incremented by 1 each time the loop is executed. It starts at 0.
operators:
    |value| == |value|
        Checks if the values have the same value and same type.
        For example, i32(0) == i16(0) would give an error because they're not the same type.
        Returns a boolean.
    |value| > |value|
        Returns true if the left value is greater than the right value.
        Throws an error if the types are mismatched.
        Returns a boolean.
    |value| < |value|
        Returns true if the left value is less than the right value.
        Throws an error if the types are mismatched.
        Returns a boolean.
    |value| >= |value|
        Returns true if the left value is greater than or equal to the right value.
        Throws an error if the types are mismatched.
        Returns a boolean.
    |value| <= |value|
        Returns true if the left value is less than or equal to the right value.
        Throws an error if the types are mismatched.
        Returns a boolean.
    |bool| and |bool|
        Returns true if the left bool and the right bool are equal.
        Throws an error if the types aren't bool's.
        Returns a boolean.
    |bool| or |bool|
        Returns true if the left bool or the right bool are equal.
        Throws an error if the types aren't bool's.
        Returns a boolean.
    not |bool|
        Inverts the boolean. Returns a boolean. Input Bool must be a Bool or an error will occur.
    |variable| += |numeric value|;
        Adds the numeric value to the variable. Types must match.
    |variable| -= |numeric value|;
        Subtracts the numeric value from the variable. Types must match.
    |variable| *= |numeric value|;
        Multiplies the variable by the numeric value. Types must match.
    |variable| /= |numeric value|;
        Divides the variable by the numeric value. Types must match.
    |numeric value| -> |typeRef|;
        Converts the numeric value to the type specified by the typeRef.
        Throws an error if the conversion is not possible.

        If the source numeric value is a smaller bit width than the destination type, the value is sign-extended to fit the destination type. For example. i8 -> i16 loses no data.
        If the source numeric value is a larger bit width than the destination type, the value is truncated to fit the destination type. For example i16 -> i8 loses data if the value is larger than 127 or smaller than -128.

        Does not work with strings. Int to string conversions will be added to the stringlib library in the future. Only numeric types supported.

        Integer -> bool converts 0 to false and any other integer to true.

        Float -> int truncates the decimal portion of the float and converts it to an integer. For example, 3.14 -> 3. For negative floats, -3.74 -> -3.

        Float -> bool converts 0.0 to false and any other float to true.
    |numeric| % |numeric|
        Returns the remainder of the left numeric value divided by the right numeric value.
        Throws an error if the types are mismatched.
        Returns a numeric value.



comments:
    //: Opens a single-line comment that terminates at the newline
    /*: begins a multi-line comment
    */: ends a multi-line comment

Things needed to be added:
    new(|typeRef|);
    insert |Identifier| as |Identifier|;
    Support for strings in the equal as well as not equal operators
    Add the stringlib library
    Add format(|string|, |vec<string>|)
    Add homogeneous vectors
    Add vector literal parsing
    While loops
    Do loops
    Break statement
    Cmd function expression
    increment and decrement operators


Philosophy of Rabil:
	Speed
	Readability
	C-style
	Systems language
	No implicit type conversions - strongly typed
	Procedural