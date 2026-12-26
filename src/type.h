#ifndef TYPE_H
#define TYPE_H

typedef enum {
  TYPE_VOID,
  TYPE_BOOL,
  TYPE_BYTE,

  TYPE_I16,
  TYPE_I32,
  TYPE_I64,

  TYPE_F32,
  TYPE_F64,

  TYPE_POINTER,
  TYPE_ARRAY,
  TYPE_SLICE,
  TYPE_FUNCTION,

  TYPE_STRUCT,
  
  TYPE_STRING,

  TYPE_RESOLVING, // internal compiler type, during resolving phase
} TypeKind;


typedef struct Type Type;

typedef struct {
  char *name;
  Type *type;
} Member;

struct Type {
  TypeKind kind;

  union {
    struct {
      Type *base;
    } Pointer;

    struct {
      Type *element;
    } Slice;

    struct {
      Type *element;
      long long length;
      int runtime_sized;
    } Array;

    struct FunctionType{
      char *name;
      Type *return_type;
      Type **parameters; // stb dynamic array
      bool is_variadic;
      bool is_extern;
    } Function;

    struct StructType {
      char *name;
      Member* members;
    } Struct;
  };
};

Type *new_type(TypeKind kind);

#endif
