package main; // declare package 

// import libc printf function
extern func printf(str: *char);

// main function
func main() : int {
	printf("Hello World!\n");
	return 0;
}
