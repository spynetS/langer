package main;
//import std.fmt.print_int;

extern func printf(fmt: *byte, bla: int);

struct Person {
	age : int = 10;
}

func main() : int {

	alfred : Person;
	printf("%d\n", alfred.age);

	return 0;
}
