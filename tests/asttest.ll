; ModuleID = 'lumen'
source_filename = "lumen"

@string = private unnamed_addr constant [12 x i8] c"hello world\00", align 1
@format = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1

define i32 @main() {
entry:
  %0 = call i32 (ptr, ...) @printf(ptr @format, ptr @string)
  ret i32 0
}

declare i32 @printf(ptr, ...)
