; ModuleID = 'lumen'
source_filename = "lumen"

define i32 @main() {
entry:
  %x = alloca i64, align 8
  store i64 10, ptr %x, align 4
  store i64 50, ptr %x, align 4
  ret i32 0
}
