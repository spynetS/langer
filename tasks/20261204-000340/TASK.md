# slices

- STATUS: OPEN
- PRIORITY: 200
- TAGS: feature

Have a slices in the language.
A pointr and a length
```
a : [5]int;      // array: the size is part of the type, the storage is right here
s : []int;       // slice: pointer + length, the data lives somewhere else


func sum(xs: []int): int { ... }   // takes a slice, so it works for any length

func main(): int {
  a : [5]int;
  sum(a);          // fixed array automatically converted to a slice (ptr = &a[0], len = 5)
  s := a[1..4];    // slicing an array gives a slice of 3 elements, pointing INTO a
  return 0;
}
```

- [x] append
- [ ] insert
- [x] pop 
- [ ] remove
- [ ] resize (set the size of the slice)

  ```go
  arr: []int;
  resize(&arr, 100);
  arr[99] = 99;
  ```
- [x] len
