# unnamed scopes

- STATUS: OPEN
- PRIORITY: 100
- TAGS: [scope]

currently no symbols are saved in unnamed scopes

```go
i := 0
while i < 10 {
    age := 10
    printf("%d\n", age);
    i += 1
}
```

produces 

error: Symbol not found

    printf("%d\n", age);
                   ^^^
langer: ../src/type_resolver.c:653: resolve_identifer: Assertion `0' failed.
