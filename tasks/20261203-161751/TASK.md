# check for return 0

- STATUS: CLOSED
- PRIORITY: 100
- TAGS: bug

No description.
```go
package main;
import std.fmt.print;

func main(): int {
    print("hej");
}
```

This should produce a error because no return.
But the compile **segfaults**
