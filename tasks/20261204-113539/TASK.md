# common_type: Assertion failed

- STATUS: OPEN
- PRIORITY: 100
- TAGS: bug

```
package main;
import std.fmt.print_int;

struct Data {
	value: int;
}

func main() : int {
	data : Data;
	data.value = 42;

	ptr := &data.value;

	*ptr = 999;

	print_int(data.value);

	return 0;
}
```

causes

This is because the parser is stuipd. Itparses the ptr variable declation as a binary because of the next line where it is a star. So it is a binary between data.value * ptr = 99.

```
langer: ../src/type_resolver.c:450: common_type: Assertion `b != NULL' failed.
```
