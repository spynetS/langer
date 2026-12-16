# Readme

[![Tests](https://github.com/spynets/langer/actions/workflows/tests.yml/badge.svg)](https://github.com/spynets/langer/actions/workflows/tests.yml)

This is a toy language I created to learn how compilers work.
The code is not that neat because I focused on getting a working
compiler done instead of good code.

<!-- It generates asm files which then is compiled with nasm and linked
with gcc to get c runtime -->

It generates LLVM IRL wich then clang compiles to a executable.

## Hello World

```go
package main;
// import print function
import std.fmt.printf;

func main() : int {
  printf("Hello World!\n");
  return 0;
}
```

## Variables

```go
package main;

func main() : int {

  // All ways to define and set value of a int
  a : int;
  a = 10;
  b : int = 10;
  c := 10;

  return 0;
}
```

## String

```go
package main;

import std.fmt.printf;

func main() : int {

  str : string; // str := "a string"
  str = "a string";
  printf("%s\n", str);

  // you can do simple operations on them
  str += " a nother one";
  printf("%s\n", str);

  print("%s\n", foo" + " and " + "bar");
  
  return 0;
}
```

## Structs

```go
package main;

import std.fmt.print;

struct Person {
  name : string;
  age : int = 18; // default value of struct
}

func main() : int {

  bob : Person;
  bob.name = "bob";
  printf("%s\n", bob.name);
  printf("%d\n", bob.age);

  return 0;
}
```

## Building compiler

```bash
mkdir build
meson setup build
meson compile -C build
```

## Running tests

Build the compiler and run the Meson test suites:

```bash
meson setup build
meson compile -C build
meson test -C build
```

To show which test failed (and its output):

```bash
meson test -C build --print-errorlogs
```

For full output from every test:

```bash
meson test -C build --verbose
```

You can also list the test suites or run one directly:

```bash
meson test -C build --list
./build/tests lexer
./build/tests parser
./build/tests symbol_table
```

Test logs are written to `build/meson-logs/testlog.txt`.

## Using compiler

```bash
./build/langer ./main.l
./main
```
