#ifndef LLVM_SLICE_H
#define LLVM_SLICE_H

#include <llvm-c/Core.h>
#include <llvm-c/Analysis.h>
#include <llvm-c/Target.h>
#include <llvm-c/TargetMachine.h>
#include <llvm-c/ExecutionEngine.h>

#include "./llvm.h"


LLVMValueRef init_slice(LLVMGenerator *lg, Ast *stmt, LLVMValueRef var);


#endif
