# passing arrays as arguments

- STATUS: CLOSED
- PRIORITY: 200
- TAGS: feature


How should passing arrays as arguments work?
Pass like this


```go

func print_arr(ptr: []int, size: int): int {
func print_arr(ptr: [10]int, size: int): int {
func print_arr(ptr: *int, size: int): int {
	i := 0
	while (i < size) {
		print_int(ptr[i])
		i = i + 1;
	}
	return 0;
}

func main() : int {
	alfred : [10]int;
	print_arr(alfred, 9)
  return 0;
}
````
