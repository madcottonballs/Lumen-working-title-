; ModuleID = 'lumen'
source_filename = "lumen"
target triple = "x86_64-pc-windows-msvc"

@format = private unnamed_addr constant [6 x i8] c"%lld\0A\00", align 1

define i32 @temp(i32 %newVal) {
entry:
  %newVal1 = alloca i32, align 4 ; reserve space for an i32 in the stack, name it newVal1
  store i32 %newVal, ptr %newVal1, align 4 ; store newVal's value in newVal1
  %newVal2 = load i32, ptr %newVal1, align 4 ; retrieve newVal1's value and store it in newVal2
  %addtmp = add i32 %newVal2, 50 ; add 50 to newVal2 and store the result in addtmp
  %y = alloca i32, align 4 ; reserve space for an i32 on the stack, call it y
  store i32 %addtmp, ptr %y, align 4 ; store the value of addtmp into y
  %y3 = load i32, ptr %y, align 4 ; create a new i32 variable called y3 and load the value of y into it
  ret i32 %y3 ; return y3
}

define i32 @main() {
entry: ; program entry
  %x = alloca i32, align 4 ; reserve space for an i32 in the stack, aligned to 4 bytes, name it x
  store i32 10, ptr %x, align 4 ; load 10 into x
  %x1 = load i32, ptr %x, align 4 ; copy the x into x1
  %calltmp = call i32 @temp(i32 %x1) ; send x1 (10) as a parameter into temp(), jump to temp definition, function returns 60 so calltmp == 60
  %printresult = call i32 (ptr, ...) @printf(ptr @format, i32 %calltmp) ; print calltmp
  ret i32 0
}

declare i32 @printf(ptr, ...)
