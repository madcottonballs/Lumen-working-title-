; ModuleID = 'lumen'
source_filename = "lumen"
target triple = "x86_64-pc-windows-msvc"

@booltrue = private unnamed_addr constant [5 x i8] c"true\00", align 1
@boolfalse = private unnamed_addr constant [6 x i8] c"false\00", align 1
@format = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1
@booltrue.1 = private unnamed_addr constant [5 x i8] c"true\00", align 1
@boolfalse.2 = private unnamed_addr constant [6 x i8] c"false\00", align 1
@format.3 = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1
@booltrue.4 = private unnamed_addr constant [5 x i8] c"true\00", align 1
@boolfalse.5 = private unnamed_addr constant [6 x i8] c"false\00", align 1
@format.6 = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1
@booltrue.7 = private unnamed_addr constant [5 x i8] c"true\00", align 1
@boolfalse.8 = private unnamed_addr constant [6 x i8] c"false\00", align 1
@format.9 = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1
@booltrue.10 = private unnamed_addr constant [5 x i8] c"true\00", align 1
@boolfalse.11 = private unnamed_addr constant [6 x i8] c"false\00", align 1
@format.12 = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1
@booltrue.13 = private unnamed_addr constant [5 x i8] c"true\00", align 1
@boolfalse.14 = private unnamed_addr constant [6 x i8] c"false\00", align 1
@format.15 = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1

define i32 @main() {
entry:
  %x = alloca i32, align 4
  store i32 10, ptr %x, align 4
  %y = alloca i32, align 4
  store i32 10, ptr %y, align 4
  %x1 = load i32, ptr %x, align 4
  %y2 = load i32, ptr %y, align 4
  %intEqualityTmp = icmp eq i32 %x1, %y2
  %booltext = select i1 %intEqualityTmp, ptr @booltrue, ptr @boolfalse
  %printresult = call i32 (ptr, ...) @printf(ptr @format, ptr %booltext)
  %x3 = load i32, ptr %x, align 4
  %y4 = load i32, ptr %y, align 4
  %intGreaterTmp = icmp sgt i32 %x3, %y4
  %booltext5 = select i1 %intGreaterTmp, ptr @booltrue.1, ptr @boolfalse.2
  %printresult6 = call i32 (ptr, ...) @printf(ptr @format.3, ptr %booltext5)
  %x7 = load i32, ptr %x, align 4
  %y8 = load i32, ptr %y, align 4
  %intLessTmp = icmp slt i32 %x7, %y8
  %booltext9 = select i1 %intLessTmp, ptr @booltrue.4, ptr @boolfalse.5
  %printresult10 = call i32 (ptr, ...) @printf(ptr @format.6, ptr %booltext9)
  %x11 = load i32, ptr %x, align 4
  %y12 = load i32, ptr %y, align 4
  %intLessOrEqTmp = icmp sle i32 %x11, %y12
  %booltext13 = select i1 %intLessOrEqTmp, ptr @booltrue.7, ptr @boolfalse.8
  %printresult14 = call i32 (ptr, ...) @printf(ptr @format.9, ptr %booltext13)
  %x15 = load i32, ptr %x, align 4
  %y16 = load i32, ptr %y, align 4
  %intGtrOrEqTmp = icmp sge i32 %x15, %y16
  %booltext17 = select i1 %intGtrOrEqTmp, ptr @booltrue.10, ptr @boolfalse.11
  %printresult18 = call i32 (ptr, ...) @printf(ptr @format.12, ptr %booltext17)
  %x19 = load i32, ptr %x, align 4
  %y20 = load i32, ptr %y, align 4
  %intInEqualityTmp = icmp ne i32 %x19, %y20
  %booltext21 = select i1 %intInEqualityTmp, ptr @booltrue.13, ptr @boolfalse.14
  %printresult22 = call i32 (ptr, ...) @printf(ptr @format.15, ptr %booltext21)
  ret i32 0
}

declare i32 @printf(ptr, ...)
