; ModuleID = 'minibasic program'

@vars = private global [26 x i32] zeroinitializer, align 16
@nl = private constant [2 x i8] c"\0A\00", align 1

declare void @writeInteger(i64)

declare void @writeString(i8*)

define i32 @main() {
entry:
  store i32 1, i32* getelementptr inbounds ([26 x i32], [26 x i32]* @vars, i64 0, i64 1), align 4
  call void @writeInteger(i64 1)
  call void @writeString(i8* getelementptr inbounds ([2 x i8], [2 x i8]* @nl, i64 0, i64 0))
  br label %loop

loop:                                             ; preds = %inside, %entry
  %iter = phi i32 [ 10, %entry ], [ %remaining, %inside ]
  %loop_cond = icmp sgt i32 %iter, 0
  br i1 %loop_cond, label %inside, label %after

inside:                                           ; preds = %loop
  %remaining = add i32 %iter, -1
  %a = load i32, i32* getelementptr inbounds ([26 x i32], [26 x i32]* @vars, i64 0, i64 0), align 16
  %b = load i32, i32* getelementptr inbounds ([26 x i32], [26 x i32]* @vars, i64 0, i64 1), align 4
  %addtmp = add i32 %b, %a
  store i32 %addtmp, i32* getelementptr inbounds ([26 x i32], [26 x i32]* @vars, i64 0, i64 2), align 8
  %ext = zext i32 %addtmp to i64
  call void @writeInteger(i64 %ext)
  call void @writeString(i8* getelementptr inbounds ([2 x i8], [2 x i8]* @nl, i64 0, i64 0))
  %b1 = load i32, i32* getelementptr inbounds ([26 x i32], [26 x i32]* @vars, i64 0, i64 1), align 4
  store i32 %b1, i32* getelementptr inbounds ([26 x i32], [26 x i32]* @vars, i64 0, i64 0), align 16
  %c2 = load i32, i32* getelementptr inbounds ([26 x i32], [26 x i32]* @vars, i64 0, i64 2), align 8
  store i32 %c2, i32* getelementptr inbounds ([26 x i32], [26 x i32]* @vars, i64 0, i64 1), align 4
  br label %loop

after:                                            ; preds = %loop
  ret i32 0
}
