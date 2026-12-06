package std.fmt;

extern func printf(fmt: *byte, ...): void;

func print(str: *byte): void {
	printf("%s\n", str)
}

func print_int(num: int): void {
	printf("%d\n",num)
}

