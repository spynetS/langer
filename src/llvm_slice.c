#include <assert.h>
#include <llvm-c/Core.h>
#include <llvm-c/Analysis.h>
#include <llvm-c/Target.h>
#include <llvm-c/TargetMachine.h>
#include <llvm-c/ExecutionEngine.h>

#include <llvm-c/Types.h>
#include "./llvm.h"

#define DEFAULT_CAP_SIZE 10

LLVMTypeRef get_llvm_type(LLVMGenerator *, Type*);


LLVMValueRef get_memory(LLVMGenerator *lg, int mem_size, Type *cast) {

  
  LLVMTypeRef ptr_type =
    LLVMPointerType(get_llvm_type(lg, cast),
                    0);

  LLVMTypeRef malloc_type =
    LLVMFunctionType(ptr_type,
                     (LLVMTypeRef[]){ LLVMInt64TypeInContext(lg->context) }, 1, 0);

  LLVMValueRef malloc_fn =
    LLVMGetNamedFunction(lg->module,
                         "malloc");

  if (!malloc_fn) {
    malloc_fn =
      LLVMAddFunction(lg->module,
                      "malloc",
                      malloc_type);
  }
  // TODO make the mem_size * size of type
  LLVMValueRef size =
    LLVMConstInt(lg->i64,
                 mem_size,
                 0);

  LLVMValueRef args[] = { size };

  return LLVMBuildCall2(lg->builder,
                   malloc_type,
                   malloc_fn,
                   args,
                   1,
                   "malloc_result");
}

// TODO make it not depend on malloc but a more generic way
LLVMValueRef init_slice(LLVMGenerator *lg, Ast *stmt, LLVMValueRef var) {


  // Retrine the element_type ssize. This is used to allocate memory
  LLVMTargetDataRef data =
    LLVMCreateTargetData(LLVMGetDataLayout(lg->module));

  LLVMTypeRef element_type = get_llvm_type(lg, stmt->type->Slice.element);

  unsigned long long type_size = LLVMABISizeOfType(data, element_type);

  LLVMDisposeTargetData(data);
  
  // init the slice
  LLVMTypeRef type = get_llvm_type(lg, stmt->type);
  
  
  LLVMValueRef cap =
    LLVMBuildStructGEP2(lg->builder, type, var, 2, "cap");
  LLVMBuildStore(lg->builder, LLVMConstInt(lg->i64, DEFAULT_CAP_SIZE, 0), cap);

  LLVMValueRef len =
    LLVMBuildStructGEP2(lg->builder, type, var, 1, "len");
  LLVMBuildStore(lg->builder, LLVMConstInt(lg->i64, 0, 0), len);

  LLVMValueRef element_size =
    LLVMBuildStructGEP2(lg->builder, type, var, 3, "element_size");
  LLVMValueRef size = LLVMSizeOf(element_type);
  LLVMBuildStore(lg->builder, size, element_size);

      
  // allocate memory for the slice array
  LLVMValueRef ptr =
    LLVMBuildStructGEP2(lg->builder, type, var, 0, "ptr");



  LLVMTypeRef element_ptr_type =
    LLVMPointerType(get_llvm_type(lg, stmt->type->Slice.element),
                    0);

    
  // TODO check memory issues
  LLVMBuildStore(lg->builder, get_memory(lg, DEFAULT_CAP_SIZE*type_size, stmt->type->Slice.element), ptr);
  return var;
}
