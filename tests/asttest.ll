; ModuleID = 'lumen'
source_filename = "lumen"
target triple = "x86_64-pc-windows-msvc"

@booltrue = private unnamed_addr constant [5 x i8] c"true\00", align 1
@boolfalse = private unnamed_addr constant [6 x i8] c"false\00", align 1
@format = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1

define i32 @main() {
entry:
  %printresult = call i32 (ptr, ...) @printf(ptr @format, ptr @booltrue)
  ret i32 0
}

declare i32 @printf(ptr, ...)
