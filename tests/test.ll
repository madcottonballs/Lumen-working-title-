; ModuleID = 'rabil'
source_filename = "rabil"
target triple = "x86_64-pc-windows-msvc"

@format = private unnamed_addr constant [4 x i8] c"%d\0A\00", align 1

define i32 @factorial(i32 %num) {
entry:
  %num1 = alloca i32, align 4
  store i32 %num, ptr %num1, align 4
  %total = alloca i32, align 4
  store i32 1, ptr %total, align 4
  %i = alloca i32, align 4
  store i32 0, ptr %i, align 4
  br label %specifiedLoopBody

specifiedLoopBody:                                ; preds = %specifiedLoopLatch, %entry
  %num2 = load i32, ptr %num1, align 4
  %i3 = load i32, ptr %i, align 4
  %subtmp = sub i32 %num2, %i3
  %tempValOfVar = load i32, ptr %total, align 4
  %commultmp = mul i32 %tempValOfVar, %subtmp
  store i32 %commultmp, ptr %total, align 4
  br label %specifiedLoopLatch

specifiedLoopLatch:                               ; preds = %specifiedLoopBody
  %valueOfIterator = load i32, ptr %i, align 4
  %addtmp = add i32 %valueOfIterator, 1
  store i32 %addtmp, ptr %i, align 4
  %num4 = load i32, ptr %num1, align 4
  %intLessTmp = icmp slt i32 %addtmp, %num4
  br i1 %intLessTmp, label %specifiedLoopBody, label %specifiedLoopMerge

specifiedLoopMerge:                               ; preds = %specifiedLoopLatch
  %total5 = load i32, ptr %total, align 4
  ret i32 %total5
}

define i32 @main() {
entry:
  %calltmp = call i32 @factorial(i32 15)
  %printresult = call i32 (ptr, ...) @printf(ptr @format, i32 %calltmp)
  ret i32 0
}

declare i32 @printf(ptr, ...)
