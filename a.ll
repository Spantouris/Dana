; ModuleID = 'zds'

@hello_x = private global [10 x i32] zeroinitializer
@hello_y = private global [10 x i8] zeroinitializer
@hello_z = private global i8 0
@string = private global [4 x i8] c"haha"

define i32 @main() {
entry:
  %FirstCall = call i32 @hello()
  ret i32 0
}

define i32 @hello() {
entry:
  store i8 97, [4 x i8]* @string
  store i32 2, i32* getelementptr inbounds ([10 x i32], [10 x i32]* @hello_x, i32 0, i32 0)
  br i1 true, label %ifcond, label %aftercond

ifcond:                                           ; preds = %entry
  store i8 97, i8* @hello_z
  br label %aftercond

aftercond:                                        ; preds = %ifcond, %entry
  ret i32 0
}

LLVM was successful.
