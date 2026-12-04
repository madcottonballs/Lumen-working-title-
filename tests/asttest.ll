; ModuleID = 'lumen'
source_filename = "lumen"
target triple = "x86_64-pc-windows-msvc"

@typeof = private unnamed_addr constant [4 x i8] c"i32\00", align 1
@format = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1
@format.1 = private unnamed_addr constant [6 x i8] c"%lld\0A\00", align 1
@format.2 = private unnamed_addr constant [6 x i8] c"%lld\0A\00", align 1

define i32 @main() {
entry:
  %x = alloca i32, align 4
  store i32 10, ptr %x, align 4
  %x1 = load i32, ptr %x, align 4
  %addtmp = add i32 %x1, 20
  %y = alloca i32, align 4
  store i32 %addtmp, ptr %y, align 4
  store i32 50, ptr %x, align 4
  %printresult = call i32 (ptr, ...) @printf(ptr @format, ptr @typeof)
  %y2 = load i32, ptr %y, align 4
  %printresult3 = call i32 (ptr, ...) @printf(ptr @format.1, i32 %y2)
  %y4 = load i32, ptr %y, align 4
  %addtmp5 = add i32 %y4, -2000
  %printresult6 = call i32 (ptr, ...) @printf(ptr @format.2, i32 %addtmp5)
  ret i32 0
}

declare i32 @printf(ptr, ...)
