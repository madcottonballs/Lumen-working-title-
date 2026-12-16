; ModuleID = 'lumen'
source_filename = "lumen"
target triple = "x86_64-pc-windows-msvc"

@string = private unnamed_addr constant [12 x i8] c"hello world\00", align 1
@format = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1
@string.1 = private unnamed_addr constant [11 x i8] c"hello oops\00", align 1
@format.2 = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1

define i32 @example() {
entry:
  br i1 true, label %then, label %merge

then:                                             ; preds = %entry
  %printresult = call i32 (ptr, ...) @printf(ptr @format, ptr @string)
  br label %merge

merge:                                            ; preds = %then, %entry
  br i1 false, label %then1, label %merge2

then1:                                            ; preds = %merge
  %printresult3 = call i32 (ptr, ...) @printf(ptr @format.2, ptr @string.1)
  br label %merge2

merge2:                                           ; preds = %then1, %merge
  ret i32 0
}

declare i32 @printf(ptr, ...)

define i32 @main() {
entry:
  %calltmp = call i32 @example()
  ret i32 0
}
