# function overloading

- STATUS: OPEN
- PRIORITY: 100
- TAGS: feature

A function could have the same name but different arguments

```go

func foo(a: int) {

}

func foo(a: int, b: int) {

}
```


To do this it's probebly needed to rewrite symbol lookup?
Or maybe return multiple symbols when doing a call or passing the argument types
to the lookup function?
