# common_type: Assertion failed

- STATUS: OPEN
- PRIORITY: 100
- TAGS:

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

```
langer: ../src/type_resolver.c:450: common_type: Assertion `b != NULL' failed.
```
