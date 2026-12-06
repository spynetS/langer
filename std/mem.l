package std.mem;

extern func malloc(size: int): *byte;
extern func free(ptr: *void): int;
