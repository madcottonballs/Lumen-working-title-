; ModuleID = 'lumen'
source_filename = "lumen"
target triple = "x86_64-pc-windows-msvc"

@string = private unnamed_addr constant [6 x i8] c"green\00", align 1
@format = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1

define i32 @main() {
entry:
  %blue = alloca ptr, align 8
  store ptr @string, ptr %blue, align 8
  %blue1 = load ptr, ptr %blue, align 8
  %printresult = call i32 (ptr, ...) @printf(ptr @format, ptr %blue1)
  ret i32 0
}

declare i32 @printf(ptr, ...)
