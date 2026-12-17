# any keyword

- STATUS: OPEN
- PRIORITY: 100
- TAGS: feature

Any is a struct that hols type information and
the data information. The compiler looks at the 
type in runtime to determine the commands to do

```go

struct __any__{
    type: Type;
    data: *byte;
}


```

