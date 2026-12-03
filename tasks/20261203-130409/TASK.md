# order of compilation in import shouldnt matter

- STATUS: CLOSED
- PRIORITY: 100
- TAGS: bug


When using imported symbols the compilation order seem to matter.

## If we have 

```go
package main;

import std.fmt.print;

func main(): int {
	print("Hello World!");
	return 0;
}
```

## and compile it with

`./langer run main.l ../std/fmt.l `

## we get

```
warning: TODO cast_float_to_int
---> main.ll
warning: TODO cast_float_to_int
warning: TODO cast_float_to_int
warning: TODO cast_float_to_int
---> std.fmt.ll
/usr/bin/ld: /tmp/main-ab47f6.o: in function `main.main':
main:(.text+0x9): undefined reference to `main.print'
clang: error: linker command failed with exit code 1 (use -v to see invocation)
sh: line 1: ./a.out: No such file or directory
```

## The differance

```diff
diff -u /home/spy/dev/langer/examples/1std.fmt.ll /home/spy/dev/langer/examples/std.fmt.ll
--- /home/spy/dev/langer/examples/1std.fmt.ll	2026-12-03 14:05:42.333129778 +0100
+++ /home/spy/dev/langer/examples/std.fmt.ll	2026-12-03 14:06:27.736363474 +0100
@@ -8,7 +8,7 @@
 
 declare void @printf(ptr, ptr, i32)
 
-define void @std.fmt.print(ptr %s) {
+define void @main.print(ptr %s) {
 entry:
   %str = alloca ptr, align 8
   store ptr %s, ptr %str, align 8

Diff finished.  Thu Dec  3 14:06:47 2026
```

