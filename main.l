package main;
//import std.fmt.print_int;

extern func printf(fmt: *byte, bla: int, str: *byte): void;

struct Person {
	age : int = 23;
	name : string = "alma";
}

func main() : int {
	alfred : Person;

	printf("%d %s\n", alfred.age, alfred.name);


	return 0;
}
