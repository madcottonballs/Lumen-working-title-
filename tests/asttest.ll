; ModuleID = 'lumen'
source_filename = "lumen"
target triple = "x86_64-pc-windows-msvc"

@format = private unnamed_addr constant [6 x i8] c"%lld\0A\00", align 1

define i32 @main() {
entry:
  %x = alloca i64, align 8
  store i64 10, ptr %x, align 4
  %x1 = load i64, ptr %x, align 4
  %addtmp = add i64 %x1, 20
  %y = alloca i64, align 8
  store i64 %addtmp, ptr %y, align 4
  store i64 50, ptr %x, align 4
  %x2 = load i64, ptr %x, align 4
  %0 = call i32 (ptr, ...) @printf(ptr @format, i64 %x2)
  ret i32 0
}

declare i32 @printf(ptr, ...)
