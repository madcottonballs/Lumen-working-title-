; ModuleID = 'lumen'
source_filename = "lumen"
target triple = "x86_64-pc-windows-msvc"

define i32 @temp() {
entry:
  %y = alloca i32, align 4
  store i32 20, ptr %y, align 4
  %y1 = load i32, ptr %y, align 4
  ret i32 %y1
}

define i32 @main() {
entry:
  %x = alloca i32, align 4
  store i32 10, ptr %x, align 4
  %calltmp = call i32 @temp()
  ret i32 0
}
