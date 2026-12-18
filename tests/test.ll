; ModuleID = 'rabil'
source_filename = "rabil"
target triple = "x86_64-pc-windows-msvc"

@format = private unnamed_addr constant [4 x i8] c"%d\0A\00", align 1

define i32 @main() {
entry:
  %i = alloca i32, align 4
  store i32 0, ptr %i, align 4
  br label %specifiedLoopBody

specifiedLoopBody:                                ; preds = %specifiedLoopLatch, %entry
  %i1 = load i32, ptr %i, align 4
  %printresult = call i32 (ptr, ...) @printf(ptr @format, i32 %i1)
  br label %specifiedLoopLatch

specifiedLoopLatch:                               ; preds = %specifiedLoopBody
  %valueOfIterator = load i32, ptr %i, align 4
  %addtmp = add i32 %valueOfIterator, 1
  store i32 %addtmp, ptr %i, align 4
  %intLessTmp = icmp slt i32 %addtmp, 10
  br i1 %intLessTmp, label %specifiedLoopBody, label %specifiedLoopMerge

specifiedLoopMerge:                               ; preds = %specifiedLoopLatch
  ret i32 0
}

declare i32 @printf(ptr, ...)
