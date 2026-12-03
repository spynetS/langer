# import renames functions

- STATUS: CLOSED
- PRIORITY: 100
- TAGS: bug

No description.

currently when importing symbol it gets renamed in both files.

In the fmt file instead of being called std.fmt.print, its called main.printf

```
package main;
import std.fmt.print;

func main() : int {
  print("Hello World!");
  return 0;
}
```
becomes
```
; ModuleID = 'main'
source_filename = "main"
target triple = "x86_64-pc-linux-gnu"

@str = private unnamed_addr constant [13 x i8] c"Hello World!\00", align 1

define i32 @main.main() {
entry:
  call void @main.print(ptr @str)
  ret i32 0
}

declare void @main.print(ptr)

define i32 @main() {
entry:
  %0 = call i32 @main.main()
  ret i32 0
}
```
and

```
; ModuleID = 'std.fmt'
source_filename = "std.fmt"
target triple = "x86_64-pc-linux-gnu"

@str = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1
@str.1 = private unnamed_addr constant [6 x i8] c"%s%d\0A\00", align 1
@str.2 = private unnamed_addr constant [1 x i8] zeroinitializer, align 1

declare void @printf(ptr, ptr, i32)

define void @main.print(ptr %s) {
entry:
  %str = alloca ptr, align 8
  store ptr %s, ptr %str, align 8
  %str1 = load ptr, ptr %str, align 8
  call void @printf(ptr @str, ptr %str1, i32 0)
  ret void
}

define void @std.fmt.print_int(i32 %n) {
entry:
  %num = alloca i32, align 4
  store i32 %n, ptr %num, align 4
  %num1 = load i32, ptr %num, align 4
  call void @printf(ptr @str.1, ptr @str.2, i32 %num1)
  ret void
}

```

