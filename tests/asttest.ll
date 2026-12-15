; ModuleID = 'lumen'
source_filename = "lumen"
target triple = "x86_64-pc-windows-msvc"

@format = private unnamed_addr constant [4 x i8] c"%d\0A\00", align 1
@format.1 = private unnamed_addr constant [4 x i8] c"%d\0A\00", align 1

define i32 @temp(i32 %newVal) {
entry:
  %newVal1 = alloca i32, align 4
  store i32 %newVal, ptr %newVal1, align 4
  %newVal2 = load i32, ptr %newVal1, align 4
  %addtmp = add i32 %newVal2, 50
  %y = alloca i32, align 4
  store i32 %addtmp, ptr %y, align 4
  %y3 = load i32, ptr %y, align 4
  ret i32 %y3
}

define i32 @main() {
entry:
  %x = alloca i32, align 4
  store i32 10, ptr %x, align 4
  %x1 = load i32, ptr %x, align 4
  %calltmp = call i32 @temp(i32 %x1)
  %printresult = call i32 (ptr, ...) @printf(ptr @format, i32 %calltmp)
  %printresult2 = call i32 (ptr, ...) @printf(ptr @format.1, i1 true)
  ret i32 0
}

declare i32 @printf(ptr, ...)
