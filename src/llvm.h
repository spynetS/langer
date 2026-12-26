#ifndef LLVM_H
#define LLVM_H

#include <llvm-c/Core.h>
#include <llvm-c/Analysis.h>
#include <llvm-c/Target.h>
#include <llvm-c/TargetMachine.h>
#include <llvm-c/ExecutionEngine.h>

#include "parser.h"
#include "symbol_table.h"

typedef struct {
  char *key;
  LLVMTypeRef value;
} LLVMTypeEntry;

typedef struct {
  char *key;
  LLVMValueRef value;
} LLVMValueEntry;


typedef struct {
  LLVMContextRef context;
  LLVMModuleRef module;
  LLVMBuilderRef builder;

  // helpers to get types without generating them
  LLVMTypeRef bool_t;
  LLVMTypeRef byte;
  LLVMTypeRef i16;
  LLVMTypeRef i32;
  LLVMTypeRef i64;

  LLVMTypeRef f32;
  LLVMTypeRef f64;

  LLVMTypeRef string;

  LLVMTypeEntry *slices;

  LLVMTypeEntry *types;
  LLVMValueEntry *values;
  LLVMValueEntry **value_stack;

  SymbolTable *sroot;    // root
  SymbolTable *scurrent; // current we create

  LLVMValueRef current_function;

} LLVMGenerator;

LLVMValueRef create_stmt(LLVMGenerator *lg, Ast *stmt);
char *gen_package(Package *package, SymbolTable *root);



#endif

