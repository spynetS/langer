#ifndef LLVM_STRING_H
#define LLVM_STRING_H

#include <llvm-c/Core.h>
#include <llvm-c/Analysis.h>
#include <llvm-c/Target.h>
#include <llvm-c/TargetMachine.h>
#include <llvm-c/ExecutionEngine.h>

#include "./llvm.h"


LLVMValueRef get_string_struct(LLVMGenerator *lg, LLVMValueRef assigne);
LLVMValueRef assign_string_value(LLVMGenerator *lg, LLVMValueRef value, LLVMValueRef assigne);
LLVMValueRef get_string_data(LLVMGenerator *lg, LLVMValueRef identifer);
LLVMValueRef get_string_len(LLVMGenerator *lg, LLVMValueRef identifer);

LLVMValueRef create_binary_string(LLVMGenerator *lg, BinaryExpr expr);
  
#endif
