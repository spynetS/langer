package std;


/*
   this is used for panic inside the runtime of the langauge
   Currently used for out of bounds check in the runtime
 */
extern func dprintf(fd: i32, fmt: *byte, index: i64, len: i64): i32;
extern func exit(code: i32): void;

func panic_bounds(index: i64, len: i64): void {
  dprintf(2, "panic: index %lld out of bounds (len %lld)\n", index, len);
  exit(1);
}
