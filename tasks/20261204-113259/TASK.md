# Cant assign type array to type i32

- STATUS: CLOSED
- PRIORITY: 100
- TAGS: bug

No description.
```
main.l:9:8: error: Can't assign type 'array' to type 'i32' 

    ptr[0] = 123;
       ^^^^^^^^^^
langer: ../src/type_resolver.c:490: resolve_assign: Assertion `0' failed.
```

```
package main;
import std.fmt.print_int;

func main() : int {
    num : [10]int;

    ptr := &num; // 

    ptr[0] = 123; // 
    ptr[5] = 456;

    print_int(num[0]);
    print_int(num[5]);

    return 0;
}
```
