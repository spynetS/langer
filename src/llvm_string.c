#include <assert.h>
#include <llvm-c/Core.h>
#include <llvm-c/Analysis.h>
#include <llvm-c/Target.h>
#include <llvm-c/TargetMachine.h>
#include <llvm-c/ExecutionEngine.h>

#include <llvm-c/Types.h>

#include "./llvm_string.h"
#include "./llvm.h"
#include "src/lexer.h"
#include "src/utils.h"

// from parser.c 
void log_span(SourceSpan span, const char* fmt, ...);

static LLVMValueRef as_string_value(LLVMGenerator *lg, LLVMValueRef v) {
  if (LLVMGetTypeKind(LLVMTypeOf(v)) == LLVMPointerTypeKind)
    return get_string_struct(lg, v);   // variable/alloca -> load it
  return v;                            // literal or call result -> already a value
}


LLVMValueRef get_string_data(LLVMGenerator *lg, LLVMValueRef v) {
  return LLVMBuildExtractValue(lg->builder, as_string_value(lg, v), 0, "str.data");
}

LLVMValueRef get_string_len(LLVMGenerator *lg, LLVMValueRef v) {
  return LLVMBuildExtractValue(lg->builder, as_string_value(lg, v), 1, "str.len");
}

LLVMValueRef assign_string_value(LLVMGenerator *lg, LLVMValueRef value, LLVMValueRef assigne) {
  LLVMValueRef str = get_string_struct(lg, assigne);
  LLVMValueRef base = LLVMBuildExtractValue(lg->builder, str, 0, "str.data");
  LLVMValueRef len  = LLVMBuildExtractValue(lg->builder, str, 1, "str.len");
  LLVMValueRef store = LLVMBuildStore(lg->builder, value, base);
  return store;
}

LLVMValueRef get_string_struct(LLVMGenerator *lg, LLVMValueRef ptr) {
  return LLVMBuildLoad2(lg->builder,
                        lg->string,
                        ptr,
                        "load");

}


LLVMValueRef build_add_string(LLVMGenerator *lg, LLVMValueRef left,
                              LLVMValueRef right) {

}

LLVMValueRef create_binary_string(LLVMGenerator *lg, BinaryExpr expr) {


  LLVMValueRef left  = create_stmt(lg, expr.left);
  LLVMValueRef right = create_stmt(lg, expr.right);


  LLVMTypeRef params[4] = { lg->string, lg->i64, lg->string, lg->i64 };

  LLVMValueRef args[4] = {
      get_string_data(lg, left),
      get_string_len(lg, left),
      get_string_data(lg, right),
      get_string_len(lg, right),
  };
  LLVMTypeRef fnty = NULL;
  LLVMValueRef fn = NULL;
  LLVMValueRef res = NULL;
  switch (expr.operator) {
  case TOKEN_PLUS:
    fnty = LLVMFunctionType(lg->string, params, 4, 0);
    fn = LLVMGetNamedFunction(lg->module, "__str_concat");
    if (!fn)
      fn = LLVMAddFunction(lg->module, "__str_concat", fnty);
    return LLVMBuildCall2(lg->builder, fnty, fn, args, 4, "tmp");

    break;
  case TOKEN_EQUAL:
    fnty = LLVMFunctionType(lg->i32, params, 4, 0);
    fn = LLVMGetNamedFunction(lg->module, "__str_eq");
    if (!fn) fn = LLVMAddFunction(lg->module, "__str_eq", fnty);
    res = LLVMBuildCall2(lg->builder, fnty, fn, args, 4, "tmp");
    return LLVMBuildICmp(lg->builder, LLVMIntNE, res, LLVMConstInt(lg->i32, 0, 0), "eq");
    break;
  case TOKEN_NOTEQUAL:
    fnty = LLVMFunctionType(lg->i32, params, 4, 0);
    fn = LLVMGetNamedFunction(lg->module, "__str_eq");
    if (!fn) fn = LLVMAddFunction(lg->module, "__str_eq", fnty);
    res = LLVMBuildCall2(lg->builder, fnty, fn, args, 4, "tmp");
    return LLVMBuildICmp(lg->builder, LLVMIntEQ, res, LLVMConstInt(lg->i32, 0, 0), "eq");
    break;

  default:
    log_span(span_combine(expr.left->span, expr.right->span),
             "error: '%s' can not be used between strings\n",
             token_kind_to_string(expr.operator));
    assert(0);
    break;

  }

  assert(fn != NULL);

}
