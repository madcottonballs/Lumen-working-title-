; ModuleID = 'lumen'
source_filename = "lumen"
target triple = "x86_64-pc-windows-msvc"

@format = private unnamed_addr constant [4 x i8] c"%d\0A\00", align 1

define i32 @example() {
entry:
  %i = alloca i32, align 4
  store i32 0, ptr %i, align 4
  br label %whileConditional

whileConditional:                                 ; preds = %whileBody, %entry
  %i1 = load i32, ptr %i, align 4
  %intLessTmp = icmp slt i32 %i1, 10
  br i1 %intLessTmp, label %whileBody, label %whileMerge

whileBody:                                        ; preds = %whileConditional
  %i2 = load i32, ptr %i, align 4
  %printresult = call i32 (ptr, ...) @printf(ptr @format, i32 %i2)
  %i3 = load i32, ptr %i, align 4
  %addtmp = add i32 %i3, 1
  store i32 %addtmp, ptr %i, align 4
  br label %whileConditional

whileMerge:                                       ; preds = %whileConditional
  ret i32 0
}

declare i32 @printf(ptr, ...)

define i32 @main() {
entry:
  %calltmp = call i32 @example()
  ret i32 0
}
