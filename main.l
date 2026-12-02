package main;
//import std.fmt.print;

extern func printf(str: *char, val: double);

func main() : int {

	al :f64 = 0.1 + 0.1;
	printf("%f\n",al);
  return 0;
}
