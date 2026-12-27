
#include <llvm-c/Core.h>
#include <llvm-c/Analysis.h>
#include <llvm-c/Target.h>
#include <llvm-c/TargetMachine.h>
#include <llvm-c/ExecutionEngine.h>

#include <llvm-c/Types.h>
#include <math.h>
#include <stdio.h>
#include <stdbool.h>
#include <assert.h>

#include "./ast.h"
#include "./type.h"
#include "./utils.h"
#include "../include/stb_ds.h"
#include "lexer.h"
#include "symbol_table.h"
#include "./llvm.h"
#include "./llvm_string.h"
#include "./llvm_slice.h"

LLVMTypeRef create_struct_decl(LLVMGenerator *lg, StructDecl struc);
LLVMTypeRef create_struct_decl_type(LLVMGenerator *lg, struct StructType struc);
LLVMTypeRef create_function_type(LLVMGenerator *lg, struct FunctionType func);
LLVMValueRef create_function(LLVMGenerator *lg, Ast *ast);
LLVMValueRef create_stmt(LLVMGenerator *lg, Ast *stmt);
LLVMValueRef generate_lvalue(LLVMGenerator *lg, Ast *expr);
LLVMValueRef gen_block(LLVMGenerator *lg, BlockStmt block);
LLVMValueRef build_assign(LLVMGenerator *lg, LLVMValueRef value, LLVMValueRef assigne, TypeKind type);


LLVMTypeRef get_slice_or_create(LLVMGenerator *lg, Type* type);

void remove_around_qoutes(char **str) {
  if((*str)[0] == '"' || (*str)[0] == '\'') (*str)++;
  if((*str)[strlen((*str))-1] == '"' || (*str)[strlen((*str))-1] == '\'') (*str)[strlen((*str))-1] = '\0';
}

void replace_escape_chars(char *str) {
  
    int r = 0, w = 0;

    while (str[r] != '\0') {
        if (str[r] == '\\') {
            r++;

            switch (str[r]) {
            case 'n': str[w++] = '\n'; break;
            case 't': str[w++] = '\t'; break;
            case 'r': str[w++] = '\r'; break;
            case '0': str[w++] = '\0'; break;
            case '\\': str[w++] = '\\'; break;
            case '"': str[w++] = '"'; break;
            case '\'': str[w++] = '\''; break;
            default: str[w++] = str[r]; break;
            }

            r++;
        } else {
            str[w++] = str[r++];
        }
    }

    str[w] = '\0';
}

void member_to_str(char *dst, MemberAccessExpr expr) {
  debug_log("====begin to make member access into string\n");

  snprintf(dst, 256, "%s", expr.member);
  
  Ast* left = expr.left;
  while(left != NULL && left->kind == AST_MEMBER) {

    char tmp[256];
    snprintf(tmp, sizeof(tmp), "%s.%s",
             left->value.member_expr.member, dst);
    snprintf(dst, 256, "%s", tmp);

    left = left->value.member_expr.left;
  }

  if (left != NULL && left->kind == AST_IDENTIFER) {
    char tmp[256];
    snprintf(tmp, sizeof(tmp), "%s.%s",
             left->value.identifer_expr.value, dst);
    snprintf(dst, 256, "%s", tmp);
  }

  debug_log("%s\n", dst);

  debug_log("====done\n");
}

void save_type(LLVMGenerator *lg, char* name, LLVMTypeRef ltype){
  shput(lg->types, name, ltype);
}

LLVMTypeRef get_type(LLVMGenerator *lg, const char* name) {
  return shget(lg->types, name);
}

static LLVMValueRef get_local_value(LLVMGenerator *lg, const char *name) {
  LLVMValueRef ptr = shget(lg->values, name);
  if (ptr != NULL) return ptr;

  for (int i = (int)arrlen(lg->value_stack) - 1; i >= 0; i--) {
    ptr = shget(lg->value_stack[i], name);
    if (ptr != NULL) return ptr;
  }
  return NULL;
}

static void push_value_scope(LLVMGenerator *lg) {
  arrput(lg->value_stack, lg->values);
  lg->values = NULL;
  sh_new_arena(lg->values);
}

static void pop_value_scope(LLVMGenerator *lg) {
  shfree(lg->values);
  lg->values = arrpop(lg->value_stack);
}

bool is_int_coercible_type(Type *t) {
  switch (t->kind) {
  case TYPE_BOOL:
  case TYPE_BYTE:
  case TYPE_I16:
  case TYPE_I32:
  case TYPE_I64:
  case TYPE_POINTER:
    return true;
  case TYPE_ARRAY:
    if (t->Array.runtime_sized) return true;
    return is_int_coercible_type(t->Array.element);
  case TYPE_STRUCT:
    for (size_t i = 0; i < arrlen(t->Struct.members); i++) {
      if (!is_int_coercible_type(t->Struct.members[i].type)) return false;
    }
    return true;
  default:
    return false;
  }
}

void get_type_layout(Type *t, int *size, int *align) {
  switch (t->kind) {
  case TYPE_BOOL:
  case TYPE_BYTE:
    *size = 1; *align = 1; return;
  case TYPE_I16:
    *size = 2; *align = 2; return;
  case TYPE_I32:
  case TYPE_F32:
    *size = 4; *align = 4; return;
  case TYPE_I64:
  case TYPE_F64:
  case TYPE_POINTER:
    *size = 8; *align = 8; return;
  case TYPE_STRING:
    *size = 16; *align = 8; return;
  case TYPE_ARRAY:
    if (t->Array.runtime_sized) {
      *size = 8; *align = 8;
    } else {
      int es, ea;
      get_type_layout(t->Array.element, &es, &ea);
      *size = es * t->Array.length;
      *align = ea;
    }
    return;
  case TYPE_STRUCT: {
    int offset = 0;
    int max_align = 1;
    for (size_t i = 0; i < arrlen(t->Struct.members); i++) {
      int ms, ma;
      get_type_layout(t->Struct.members[i].type, &ms, &ma);
      if (ma > max_align) max_align = ma;
      offset = (offset + ma - 1) / ma * ma;
      offset += ms;
    }
    offset = (offset + max_align - 1) / max_align * max_align;
    *size = offset;
    *align = max_align;
    return;
  }
  default:
    *size = 8; *align = 8; return;
  }
}

// SysV x86_64 passes small all-integer structs as a single integer register.
// Returns the coerced bit width for such structs, or 0 if no coercion applies.
int struct_int_abi_bits(Type *t) {
  if (t->kind != TYPE_STRUCT) return 0;
  if (!is_int_coercible_type(t)) return 0;
  int size, align;
  get_type_layout(t, &size, &align);
  if (size <= 0 || size > 8) return 0;
  return size * 8;
}

LLVMTypeRef get_llvm_type(LLVMGenerator *lg, Type *type) {
  assert(type != NULL);
  switch (type->kind) {
  case TYPE_VOID: return LLVMVoidTypeInContext(lg->context);    
  case TYPE_BOOL: return lg->bool_t;
  case TYPE_BYTE: return lg->byte;
  case TYPE_I16: return lg->i16;
  case TYPE_I32: return lg->i32;
  case TYPE_I64: return lg->i64;

  case TYPE_F32: return lg->f32;
  case TYPE_F64: return lg->f64;
  case TYPE_STRING: return lg->string;
  case TYPE_STRUCT:
    debug_log("FINDING STRUCT '%s'\n", type->Struct.name);
    LLVMTypeRef gtype = get_type(lg, type->Struct.name);
    if(gtype == NULL) {
      // It should exist becuase type resolver hasnt crashed
      // se we generat the struct
      return create_struct_decl_type(lg, type->Struct);
    }
    
    return gtype;
  case TYPE_POINTER:
    return LLVMPointerType(get_llvm_type(lg, type->Pointer.base), 0);
  case TYPE_FUNCTION:
    panic("TODO LLVM FUNCTION TYPE");
    break;
  case TYPE_SLICE:
    //LLVMTypeRef element_type = get_llvm_type(lg, type->Array.element);
    return get_slice_or_create(lg, type);
  case TYPE_ARRAY:
    LLVMTypeRef element_type = get_llvm_type(lg, type->Array.element);
    // if we are runtime sized we are infact a ptr bro
    if (type->Array.runtime_sized == 1) {
      return LLVMPointerType(element_type, 0);
    }
    return LLVMArrayType2(element_type, type->Array.length);
    break;
  default:
    printf("=============\n");
    printf("%s\n", type_kind_name(type->kind));
    printf("TODO NOT AN LLVM TYPE\n");
    printf("==============\n");
    assert(0);
    break;
  }
  return NULL;
}

LLVMValueRef create_call(LLVMGenerator *lg, CallExpr expr) {
  // TODO clean this up

  char name[256];
  Type* return_type = NULL;
  Symbol *sym = NULL;
  // first we retrive the name and return type of the function
  // that is called using the symbol table
  if(expr.left->kind == AST_MEMBER) {
    sym = symbol_lookup_path(lg->sroot, expr.left->value.member_expr);
    assert(sym != NULL);
    assert(sym->kind == SYMBOL_FUNCTION);
  } else if (expr.left->kind == AST_IDENTIFER) {
    // becuase the name can be without package prefix
    // foo(), instead of main.foo()
    // we need to find the symbol and use that name
    sym =
        symbol_lookup(lg->sroot, expr.left->value.identifer_expr.value);
    if (sym->kind == SYMBOL_IMPORT) {
      sym = sym->import.symbol;
    }
    assert(sym != NULL);
    assert(sym->kind == SYMBOL_FUNCTION);
    assert(sym->type != NULL);
    assert(sym->type->kind != TYPE_RESOLVING);
  } else {
    assert(false);
  }

  snprintf(name, sizeof(name), "%s", sym->type->Function.name);
  return_type = sym->type->Function.return_type;

  LLVMValueRef function = LLVMGetNamedFunction(lg->module, name);

  if(function == NULL){
    print_ast(expr.left, 0);
    LLVMTypeRef fn_type = create_function_type(lg, sym->type->Function);
    function = LLVMAddFunction(
                               lg->module,
                               name,
                               fn_type
                              );
  }

  LLVMTypeRef ftype = LLVMGlobalGetValueType(function);
  size_t pl = arrlen(expr.parameters);
  size_t formal = arrlen(sym->type->Function.parameters);
  LLVMValueRef args[pl];
  for(size_t i = 0; i < pl; i ++ ) {
    LLVMValueRef val = create_stmt(lg, expr.parameters[i]);
    if (sym->type->Function.is_extern && i < formal) {
      Type *pt = sym->type->Function.parameters[i];
      int abi_bits = struct_int_abi_bits(pt);
      if (abi_bits > 0) {
        LLVMTypeRef struct_ty = get_llvm_type(lg, pt);
        LLVMTypeRef abi_ty = LLVMIntTypeInContext(lg->context, abi_bits);
        LLVMValueRef tmp = LLVMBuildAlloca(lg->builder, struct_ty, "abi.tmp");
        LLVMBuildStore(lg->builder, val, tmp);
        val = LLVMBuildLoad2(lg->builder, abi_ty, tmp, "abi.load");
      }
    } else if (sym->type->Function.is_extern &&
               sym->type->Function.is_variadic) {
      // C default argument promotions for variadic arguments:
      // bool/byte/i16 -> int (i32), f32 -> double (f64).
      LLVMTypeRef vty = LLVMTypeOf(val);
      LLVMTypeKind vkind = LLVMGetTypeKind(vty);
      if (vkind == LLVMIntegerTypeKind) {
        unsigned bits = LLVMGetIntTypeWidth(vty);
        if (bits < 32) {
          LLVMTypeRef i32 = LLVMInt32TypeInContext(lg->context);
          if (bits == 1) {
            val = LLVMBuildZExt(lg->builder, val, i32, "vararg");
          } else {
            val = LLVMBuildSExt(lg->builder, val, i32, "vararg");
          }
        }
      } else if (vkind == LLVMFloatTypeKind) {
        val = LLVMBuildFPExt(
            lg->builder,
            val,
            LLVMDoubleTypeInContext(lg->context),
            "vararg");
      }
    }
    args[i] = val;
  }
  
  char cname[6];
  cname[0] = '\0';
  if (return_type->kind != TYPE_VOID) {
    snprintf(cname, 5, "val");
  } 

  LLVMValueRef result =
    LLVMBuildCall2(
                   lg->builder,
                   ftype,
                   function,
                   args,
                   pl,
                   cname
                  );

  if (sym->type->Function.is_extern) {
    int abi_bits = struct_int_abi_bits(return_type);
    if (abi_bits > 0) {
      LLVMTypeRef struct_ty = get_llvm_type(lg, return_type);
      LLVMTypeRef abi_ty = LLVMIntTypeInContext(lg->context, abi_bits);
      LLVMValueRef tmp = LLVMBuildAlloca(lg->builder, abi_ty, "abi.ret");
      LLVMBuildStore(lg->builder, result, tmp);
      result = LLVMBuildLoad2(lg->builder, struct_ty, tmp, "abi.struct");
    }
  }

  return result;
}


LLVMValueRef create_assign(LLVMGenerator *lg, AssignExpr expr) {
  if (expr.left->kind == AST_IDENTIFER) {
    LLVMValueRef ptr = get_local_value(lg, expr.left->value.identifer_expr.value);
    assert(ptr != NULL);
    LLVMValueRef value = create_stmt(lg, expr.value);
    assert(expr.left->type != NULL);
    return build_assign(lg, value, ptr, expr.left->type->kind);
  }
  else if (expr.left->kind == AST_MEMBER) {
    LLVMValueRef ptr = generate_lvalue(lg, expr.left);
    LLVMValueRef value = create_stmt(lg, expr.value);
    return LLVMBuildStore(lg->builder, value, ptr);
  }
  else if (expr.left->kind == AST_INDEX) {
    LLVMValueRef ptr = generate_lvalue(lg, expr.left);
    LLVMValueRef value = create_stmt(lg, expr.value);
    return LLVMBuildStore(lg->builder, value, ptr);
  }
  else if (expr.left->kind == AST_UNARY && expr.left->value.unary_expr.operator == TOKEN_STAR) {
    LLVMValueRef ptr = generate_lvalue(lg, expr.left);
    LLVMValueRef value = create_stmt(lg, expr.value);
    return LLVMBuildStore(lg->builder, value, ptr);
  }

      

  log_span(expr.left->span, "error: type '%s' cant be assigned to \n", ast_kind_to_string(expr.left->kind));

  assert(0);
  return NULL;
}

LLVMValueRef build_add(LLVMGenerator *lg, LLVMValueRef left, LLVMValueRef right, bool f) {
  return f == false ? LLVMBuildAdd(lg->builder, left, right, "tmp") : LLVMBuildFAdd(lg->builder, left, right, "tmp");
}



LLVMValueRef create_binary(LLVMGenerator *lg, BinaryExpr expr) {
  assert(expr.left != NULL);
  assert(expr.right != NULL);
  assert(expr.left->type != NULL);
  assert(expr.right->type != NULL);

  LLVMValueRef left  = create_stmt(lg, expr.left);
  LLVMValueRef right = create_stmt(lg, expr.right);

  LLVMBuilderRef b = lg->builder;

  // figure out if we need to do float operations
  bool lf = false;
  bool rf = false;

  if (expr.left->type->kind == TYPE_STRING) {
    if (expr.right->type->kind == TYPE_STRING) {
      return create_binary_string(lg, expr);
    }
  }
  
  switch(expr.left->type->kind){
  case TYPE_F32:
  case TYPE_F64:
    lf = true;
    break;
    
  default: lf = false;
  }
  
  switch(expr.right->type->kind){
  case TYPE_F32:
  case TYPE_F64:
    rf = true;
    break;
  default:
    
    rf = false;
  }
  bool floating = rf || lf;
  bool is_u = false;
  debug_log("operator %s and we are floating? %s for (%s, %s)\n",
            token_kind_to_string(expr.operator), floating ? "yes" : "no",
            type_kind_name(expr.left->type->kind),
            type_kind_name(expr.right->type->kind));
  
  switch (expr.operator) {
  case TOKEN_PLUS:
    return !floating ? LLVMBuildAdd(b, left, right, "tmp") : LLVMBuildFAdd(b, left, right, "tmpf");
  case TOKEN_MINUS:
    return !floating ? LLVMBuildSub(b, left, right, "tmp") : LLVMBuildFSub(b, left, right, "tmpf");
  case TOKEN_STAR:
    return !floating ? LLVMBuildMul(b, left, right, "tmp") : LLVMBuildFMul(b, left, right, "tmpf");
  case TOKEN_MOD:
    return !is_u ? LLVMBuildSRem(b, left, right, "tmp") : LLVMBuildURem(b, left, right, "tmpf");
  case TOKEN_SLASH:
    if (floating)
      return LLVMBuildFDiv(b, left, right, " tmpf");
    else if (is_u)
      return LLVMBuildUDiv(b, left, right, "tmp");
    else
      return LLVMBuildSDiv(b, left, right, "tmp");
  case TOKEN_LESS:
    if (floating)
      return LLVMBuildFCmp(b, LLVMRealOLT, left, right, "cond");
    else if (is_u)
      return LLVMBuildICmp(b, LLVMIntULT, left, right, "cond");
    else
      return LLVMBuildICmp(b, LLVMIntSLT, left, right, "cond");
  case TOKEN_GREATER:
    if (floating)
      return LLVMBuildFCmp(b, LLVMRealOGT, left, right, "cond");
    else if (is_u)
      return LLVMBuildICmp(b, LLVMIntUGT, left, right, "cond");
    else
      return LLVMBuildICmp(b, LLVMIntSGT, left, right, "cond");
  case TOKEN_LE:
    if (floating)
      return LLVMBuildFCmp(b, LLVMRealOLE, left, right, "cond");
    else if (is_u)
      return LLVMBuildICmp(b, LLVMIntULE, left, right, "cond");
    else
      return LLVMBuildICmp(b, LLVMIntSLE, left, right, "cond");
  case TOKEN_GE:
    if (floating)
      return LLVMBuildFCmp(b, LLVMRealOGE, left, right, "cond");
    else if (is_u)
      return LLVMBuildICmp(b, LLVMIntUGE, left, right, "cond");
    else
      return LLVMBuildICmp(b, LLVMIntSGE, left, right, "cond");
  case TOKEN_EQUAL:
    return (!floating) ? LLVMBuildICmp(b, LLVMIntEQ, left, right, "cond") : LLVMBuildFCmp(b, LLVMRealOEQ, left, right, "cond");
  case TOKEN_NOTEQUAL:
    return (!floating) ? LLVMBuildICmp(b, LLVMIntNE, left, right, "cond") : LLVMBuildFCmp(b, LLVMRealONE, left, right, "cond");
  default:
    assert(0);
  }




  return NULL;
}

int get_struct_member_index(Type *pt, const char *member) {
  Member *members = NULL;
  switch(pt->kind) {
  case TYPE_STRUCT:
    members = pt->Struct.members;
    break;
  case TYPE_SLICE:
    if (strcmp(member, "len") == 0)
      return 1;
    assert(0 && "not supported");
  case TYPE_STRING:
    // FIXME this and in typeresolver member access resolve feels like a hack
    if (strcmp(member, "len") == 0) return 1;
    if (strcmp(member, "data") == 0) return 0;
  default: assert(0);
  }

  for(size_t i = 0; i < arrlen(members); i ++) {
    if(strcmp(members[i].name, member) == 0) {
      return i;
    }
  }
  return -1;
}

LLVMValueRef create_member_access(LLVMGenerator *lg, MemberAccessExpr expr) {

  Ast *left = expr.left;
  LLVMValueRef parent = generate_lvalue(lg, left);
  Type *parent_type = left->type;
  const char *member = expr.member;
  
  //if the left side is a pointer
  if (parent_type->kind == TYPE_POINTER) {
    parent_type = parent_type->Pointer.base;
    parent = LLVMBuildLoad2(
        lg->builder,
        LLVMPointerType(get_llvm_type(lg, parent_type), 0),
        parent,
        "deref"
    );
  }

  int index = get_struct_member_index(parent_type, member);
  assert(index >= 0);
  assert(parent_type != NULL);
  LLVMTypeRef llvm_type = get_llvm_type(lg, parent_type);

  return LLVMBuildStructGEP2(
                             lg->builder,
                             llvm_type,
                             parent,
                             index,
                             member
                            );
}

void emit_bounds_check(
    LLVMGenerator *lg,
    LLVMValueRef index,
    LLVMValueRef len
) {
    LLVMBuilderRef b = lg->builder;

    LLVMValueRef fn = LLVMGetBasicBlockParent(LLVMGetInsertBlock(b));

    LLVMTypeRef i64 = LLVMInt64TypeInContext(lg->context);

    // Normalize index to i64.
    LLVMTypeRef idx_ty = LLVMTypeOf(index);

    LLVMValueRef index64 = index;

    if (LLVMGetTypeKind(idx_ty) == LLVMIntegerTypeKind) {
        unsigned bits = LLVMGetIntTypeWidth(idx_ty);

        if (bits < 64)
            index64 = LLVMBuildSExt(b, index, i64, "index64");
        else if (bits > 64)
            index64 = LLVMBuildTrunc(b, index, i64, "index64");
    }

    // Normalize length to i64.
    LLVMValueRef len64 = len;

    if (LLVMGetTypeKind(LLVMTypeOf(len)) == LLVMIntegerTypeKind) {
        unsigned bits = LLVMGetIntTypeWidth(LLVMTypeOf(len));

        if (bits < 64)
            len64 = LLVMBuildZExt(b, len, i64, "len64");
        else if (bits > 64)
            len64 = LLVMBuildTrunc(b, len, i64, "len64");
    }

    // Unsigned comparison catches negative indices too.
    LLVMValueRef oob = LLVMBuildICmp(
        b,
        LLVMIntUGE,
        index64,
        len64,
        "oob"
    );

    LLVMBasicBlockRef fail_bb =
        LLVMAppendBasicBlockInContext(lg->context, fn, "bounds.fail");

    LLVMBasicBlockRef ok_bb =
        LLVMAppendBasicBlockInContext(lg->context, fn, "bounds.ok");

    LLVMBuildCondBr(b, oob, fail_bb, ok_bb);

    // Failure block
    LLVMPositionBuilderAtEnd(b, fail_bb);

    LLVMTypeRef params[] = { i64, i64 };
    LLVMTypeRef panic_ty =
        LLVMFunctionType(LLVMVoidTypeInContext(lg->context), params, 2, 0);

    LLVMValueRef panic =
        LLVMGetNamedFunction(lg->module, "std.panic_bounds");

    if (!panic)
        panic = LLVMAddFunction(lg->module, "std.panic_bounds", panic_ty);

    LLVMValueRef args[] = { index64, len64 };

    LLVMBuildCall2(b, panic_ty, panic, args, 2, "");
    LLVMBuildUnreachable(b);

    // Continue in success block
    LLVMPositionBuilderAtEnd(b, ok_bb);
}

LLVMValueRef create_index_expr(LLVMGenerator *lg, IndexExpr expr) {
  LLVMValueRef base;
  LLVMTypeRef elem_type;
  LLVMValueRef len = NULL; // NULL = no bounds check

  switch (expr.left->type->kind) {
  case TYPE_POINTER:
    base = create_stmt(lg, expr.left);
    elem_type = get_llvm_type(lg, expr.left->type->Pointer.base);
    break;
  case TYPE_ARRAY:
    base =  generate_lvalue(lg, expr.left);
    elem_type = get_llvm_type(lg, expr.left->type->Array.element);
    if (!expr.left->type->Array.runtime_sized)
      len = LLVMConstInt(lg->i64, expr.left->type->Array.length, 0);
    break;
  case TYPE_SLICE:
    // TODO we want to set the base to the ptr of the slice struct
    LLVMValueRef slice = generate_lvalue(lg, expr.left);
    LLVMTypeRef slice_type = get_llvm_type(lg, expr.left->type);
    LLVMValueRef data_ptr = LLVMBuildStructGEP2(
        lg->builder,
        slice_type,
        slice,
        0,
        "data_ptr"
    );
    // Load actual data pointer
    base = LLVMBuildLoad2(
        lg->builder,
        LLVMPointerType(
            get_llvm_type(lg, expr.left->type->Slice.element), 0
        ),
        data_ptr,
        "data"
    );

    len = LLVMBuildStructGEP2(lg->builder, slice_type, slice, 1, "slice_len");


    elem_type = get_llvm_type(lg, expr.left->type->Slice.element);
    /* if (!expr.left->type->Array.runtime_sized) */
    /*   len = LLVMConstInt(lg->i64, expr.left->type->Array.length, 0); */
    break;
  case TYPE_STRING:
    LLVMValueRef str = create_stmt(lg, expr.left);
    base      = LLVMBuildExtractValue(lg->builder, str, 0, "str.data");
    len       = LLVMBuildExtractValue(lg->builder, str, 1, "str.len");
    elem_type = lg->byte;
    break;
  default:
    assert(0 && "Not supported for indexing");
  }

  LLVMValueRef index = create_stmt(lg, expr.index);

  // check bounds
  // TODO make a runtime dynamic array
  if (len) {
        // 1. Compile-time check for constant indices
    if (LLVMIsAConstantInt(index) && expr.left->type->kind == TYPE_ARRAY) {
      long long i = LLVMConstIntGetSExtValue(index);
      if (i < 0 || i >= (long long)(expr.left->type->Array.length)) {
        log_span(expr.left->span,
                 "error: index %lld out of bounds for array of length %zu", i,
                 expr.left->type->Array.length);
        assert(0);
      }
    } else {
      // 2. Runtime check for everything else
      LLVMValueRef loaded_len = LLVMBuildLoad2(lg->builder, lg->i64, len, "loaded_len");
      emit_bounds_check(lg, index, loaded_len);
    }
  }


  return LLVMBuildGEP2(lg->builder, elem_type, base, &index, 1, "index");
}

LLVMValueRef create_unary_expr(LLVMGenerator *lg, UnaryExpr expr) {
    switch (expr.operator) {
    case TOKEN_STAR: {
        // Get the address of the variable containing the pointer
        LLVMValueRef ptr_addr = generate_lvalue(lg, expr.operand);

        Type *ptr_type = expr.operand->type->Pointer.base;
        
        // Load the actual pointer
        return LLVMBuildLoad2(
            lg->builder,
            LLVMPointerType(get_llvm_type(lg, ptr_type), 0),
            ptr_addr,
            "deref"
        );
    }
    case TOKEN_AMPER:
      return generate_lvalue(lg, expr.operand);
    default:
        assert(0);
    }
}
// TODO fix so len of the slice is fgenerated for member access
LLVMValueRef generate_lvalue(LLVMGenerator *lg, Ast *expr) {
  assert(expr != NULL);
  
  switch(expr->kind) {
  case AST_MEMBER: return create_member_access(lg, expr->value.member_expr);
  case AST_IDENTIFER:{
    assert(expr->kind == AST_IDENTIFER);
    //    assert(expr->type != NULL);

    char *name = expr->value.identifer_expr.value;
    LLVMValueRef ptr = get_local_value(lg, name);


    assert(ptr != NULL);
    return ptr;
  }
  case AST_INDEX: return create_index_expr(lg, expr->value.index_expr);
  case AST_UNARY: return create_unary_expr(lg, expr->value.unary_expr);
  default:
    log_span(expr->span, "error: cant produce lvalue for '%s'\n", ast_kind_to_string(expr->kind));
    assert(0);
  }
}

LLVMBasicBlockRef create_if(LLVMGenerator *lg, IfStmt stmt) {

  LLVMContextRef c = lg->context;
  LLVMValueRef fn = lg->current_function;

  LLVMBasicBlockRef cond_bb =
    LLVMAppendBasicBlockInContext(c,fn, "if.cond");

  LLVMBasicBlockRef body_bb =
    LLVMAppendBasicBlockInContext(c,fn, "if.body");

  LLVMBasicBlockRef elif_bb;
  if (stmt.else_if_stmt != NULL) {
    assert(stmt.else_if_stmt->kind == AST_IF);
    elif_bb = create_if(lg, stmt.else_if_stmt->value.if_stmt);
  }
  
  LLVMBasicBlockRef else_bb =
    LLVMAppendBasicBlockInContext(c,fn, "if.else");

  LLVMBasicBlockRef end_bb =
    LLVMAppendBasicBlockInContext(c,fn, "if.end");

  LLVMBuildBr(lg->builder, cond_bb);
  LLVMPositionBuilderAtEnd(lg->builder, cond_bb);
  
  LLVMValueRef cond = create_stmt(lg, stmt.condition);
  LLVMBuildCondBr(lg->builder, cond, body_bb, else_bb);

  // go to body end
  LLVMPositionBuilderAtEnd(lg->builder, body_bb);
  create_stmt(lg, stmt.body);

  // go to end
  if (stmt.else_if_stmt != NULL) {
    LLVMBuildBr(lg->builder, elif_bb);
  } else {
    LLVMBuildBr(lg->builder, end_bb);
  }


  LLVMPositionBuilderAtEnd(lg->builder, else_bb);
  if(stmt.else_body != NULL) create_stmt(lg, stmt.else_body);

  LLVMBuildBr(lg->builder, end_bb);
 

  LLVMPositionBuilderAtEnd(lg->builder, end_bb);
  return body_bb;
}

void create_while(LLVMGenerator *lg, WhileStmt stmt) {
  LLVMContextRef c = lg->context;
  LLVMValueRef fn = lg->current_function;

  LLVMBasicBlockRef cond_bb =
    LLVMAppendBasicBlockInContext(c, fn, "while.cond");
  LLVMBasicBlockRef body_bb =
    LLVMAppendBasicBlockInContext(c, fn, "while.body");
  LLVMBasicBlockRef end_bb =
    LLVMAppendBasicBlockInContext(c, fn, "while.end");

  LLVMBuildBr(lg->builder, cond_bb);
  LLVMPositionBuilderAtEnd(lg->builder, cond_bb);

  LLVMValueRef cond = create_stmt(lg, stmt.condition);

  LLVMBuildCondBr(lg->builder, cond, body_bb, end_bb);

  LLVMPositionBuilderAtEnd(lg->builder, body_bb);
  create_stmt(lg, stmt.block);

  LLVMBuildBr(lg->builder, cond_bb);
  LLVMPositionBuilderAtEnd(lg->builder, end_bb);
}

void create_for(LLVMGenerator *lg, ForStmt stmt) {

  assert(stmt.type == FOR_C_STYLE);

  LLVMContextRef c = lg->context;
  LLVMValueRef fn = lg->current_function;

  LLVMBasicBlockRef cond_bb =
    LLVMAppendBasicBlockInContext(c, fn, "for.cond");
  LLVMBasicBlockRef body_bb =
    LLVMAppendBasicBlockInContext(c, fn, "for.body");
  LLVMBasicBlockRef end_bb =
    LLVMAppendBasicBlockInContext(c, fn, "for.end");


  LLVMValueRef var = create_stmt(lg, stmt.as.c_style.var_decl);

  LLVMBuildBr(lg->builder, cond_bb);
  LLVMPositionBuilderAtEnd(lg->builder, cond_bb);

  LLVMValueRef cond = create_stmt(lg, stmt.as.c_style.condition);

  LLVMBuildCondBr(lg->builder, cond, body_bb, end_bb);

  LLVMPositionBuilderAtEnd(lg->builder, body_bb);
  create_stmt(lg, stmt.as.c_style.body);
  create_stmt(lg, stmt.as.c_style.increment);

  LLVMBuildBr(lg->builder, cond_bb);
  LLVMPositionBuilderAtEnd(lg->builder, end_bb);
}


LLVMValueRef create_int_literal(LLVMGenerator *lg, Ast *stmt) {
  assert(stmt != NULL);
  assert(stmt->kind == AST_INTEGER_LITERAL);
  assert(stmt->type != NULL);
  
  switch(stmt->type->kind) {
  case TYPE_BYTE: return LLVMConstInt(lg->byte, stmt->value.int_expr.value, false);
  case TYPE_I16:  return LLVMConstInt(lg->i16,  stmt->value.int_expr.value, false);
  case TYPE_I32:  return LLVMConstInt(lg->i32,  stmt->value.int_expr.value, false);
  case TYPE_I64:  return LLVMConstInt(lg->i64,  stmt->value.int_expr.value, false);

  case TYPE_F32:  return LLVMConstReal(lg->f32,  stmt->value.int_expr.value);
  case TYPE_F64:  return LLVMConstReal(lg->f64,  stmt->value.int_expr.value);
  default: assert(0);
  }
  printf("%s\n", type_kind_name(stmt->type->kind));
  assert(0 && "Wrong type");
}

LLVMValueRef create_float_literal(LLVMGenerator *lg, Ast *stmt) {
  assert(stmt != NULL);
  assert(stmt->kind == AST_FLOAT_LITERAL);
  assert(stmt->type != NULL);
  
  switch(stmt->type->kind) {
  case TYPE_BYTE: return LLVMConstInt(lg->byte, stmt->value.float_expr.value, false);
  case TYPE_I16:  return LLVMConstInt(lg->i16,  stmt->value.float_expr.value, false);
  case TYPE_I32:  return LLVMConstInt(lg->i32,  stmt->value.float_expr.value, false);
  case TYPE_I64:  return LLVMConstInt(lg->i64,  stmt->value.float_expr.value, false);

  case TYPE_F32:  return LLVMConstReal(lg->f32,  stmt->value.float_expr.value);
  case TYPE_F64:  return LLVMConstReal(lg->f64,  stmt->value.float_expr.value);
  default: assert(0);
  }
  assert(0 && "Wrong type");
}

LLVMValueRef cast_float_to_float(
    LLVMGenerator *lg,
    LLVMValueRef value,
    Type *from,
    Type *to
) {
  if (from->kind == TYPE_F32 && to->kind == TYPE_F64) {
    debug_log("CREATING F32 to F64 cast\n");
        return LLVMBuildFPExt(
            lg->builder,
            value,
            LLVMDoubleTypeInContext(lg->context),
            "fpext"
        );
    }

    if (from->kind == TYPE_F64 && to->kind == TYPE_F32) {
      debug_log("CREATING F64 to F32 cast\n");
        return LLVMBuildFPTrunc(
            lg->builder,
            value,
            LLVMFloatTypeInContext(lg->context),
            "fptrunc"
        );
    }
    return value;
}

unsigned get_int_bit_width(Type *type) {
    switch (type->kind) {
        case TYPE_BYTE:  return 8;
        case TYPE_I16: return 16;
        case TYPE_I32: return 32;
        case TYPE_I64: return 64;
        default:
          printf("%s\n", type_kind_name(type->kind));
          assert(0 && "Not an integer type");
            return 0;
    }
}

LLVMValueRef cast_int_to_int(
    LLVMGenerator *lg,
    LLVMValueRef value,
    Type *from,
    Type *to
) {

  // only integer-to-integer casts are handled here
  bool from_int = from->kind == TYPE_BYTE || from->kind == TYPE_I16 ||
                  from->kind == TYPE_I32 || from->kind == TYPE_I64;
  bool to_int = to->kind == TYPE_BYTE || to->kind == TYPE_I16 ||
                to->kind == TYPE_I32 || to->kind == TYPE_I64;
  if (!from_int || !to_int) {
    return value;
  }
  
  unsigned from_bits = get_int_bit_width(from);
  unsigned to_bits = get_int_bit_width(to);

  if (from_bits < to_bits) {
    return LLVMBuildSExt(
                         lg->builder,
                         value,
                         get_llvm_type(lg, to),
                         "sext"
                        );
  }

  if (from_bits > to_bits) {
    return LLVMBuildTrunc(
                          lg->builder,
                          value,
                          get_llvm_type(lg, to),
                          "trunc"
                         );
  }

    return value;
}

LLVMValueRef cast_float_to_int(
    LLVMGenerator *lg,
    LLVMValueRef value,
    Type *from,
    Type *to
) {

  if (from->kind == TYPE_F32 && to->kind == TYPE_I32) {
    LLVMTypeRef target_type = get_llvm_type(lg, to);
    return LLVMBuildFPToSI(
                           lg->builder,
                           value,
                           target_type,
                           "fptosi"
                          );
  }
  return value;
}

LLVMValueRef cast_int_to_float(LLVMGenerator *lg, LLVMValueRef value, Type *from, Type *to) {
  LLVMTypeRef target = NULL;

  switch (to->kind) {
  case TYPE_F32:
    target = LLVMFloatTypeInContext(lg->context);
    break;

  case TYPE_F64:
    target = LLVMDoubleTypeInContext(lg->context);
    break;

  default:
    return value;
  }

  switch (from->kind) {
  case TYPE_BYTE:
  case TYPE_I16:
  case TYPE_I32:
  case TYPE_I64:
    return LLVMBuildSIToFP(
                           lg->builder, value, target, "sitofp"
                          );

  default:
    return value;
  }
}

LLVMValueRef cast_string_to_bytearr(LLVMGenerator *lg, LLVMValueRef value, Type *from, Type *to, Ast *node) {
  if (from->kind == TYPE_STRING &&
      to->kind == TYPE_POINTER) {
    // TODO check if the pointer is bytes
    assert(node->type->kind == TYPE_STRING && "Chcecker should check this");

    return LLVMBuildExtractValue(lg->builder, value, 0, "str.data");

    /* char *name = node->value.identifer_expr.value; */
    /* LLVMValueRef ptr = shget(lg->values, name); */
    /* LLVMValueRef data = get_string_data(lg, ptr); */
    //return data;
  }
  return value;
}

LLVMValueRef create_cast(LLVMGenerator *lg, CastExpr cast) {
  LLVMValueRef value = create_stmt(lg, cast.expression);

  value = cast_float_to_float(lg, value, cast.expression->type, cast.cast_type);
  value = cast_int_to_int(lg, value, cast.expression->type, cast.cast_type);
  value = cast_float_to_int(lg, value, cast.expression->type, cast.cast_type);
  value = cast_int_to_float(lg, value, cast.expression->type, cast.cast_type);
  value = cast_string_to_bytearr(lg, value, cast.expression->type, cast.cast_type, cast.expression);

  return value;
}

LLVMValueRef create_sizeof(LLVMGenerator *lg, Type* type) {

  LLVMTypeRef ltype = get_llvm_type(lg, type);

  LLVMValueRef size = LLVMSizeOf(ltype);
  // FIXME use u64
  size = LLVMBuildIntCast2(lg->builder, size, lg->i64, 0, "sizeof");
  return size;
}

LLVMValueRef create_del(LLVMGenerator *lg, Ast *ptr) {
  assert(ptr->type->kind == TYPE_POINTER);
  Type *arg_type = ptr->type->Pointer.base;


    LLVMValueRef arr = generate_lvalue(lg, ptr);
  LLVMValueRef args[] = { arr, };
  LLVMTypeRef param_types[] = {
    LLVMPointerType(LLVMInt8TypeInContext(lg->context), 0),
  };
  LLVMTypeRef del_type =
    LLVMFunctionType(lg->i64, param_types, 1, 0);

  LLVMValueRef del_func = NULL;
  int l = 32;
  char fun_name[l];
  switch (arg_type->kind) {
  case TYPE_ARRAY:
    if (!arg_type->Array.runtime_sized)
      assert(0 && "Ermm what the sigma?");
  case TYPE_SLICE:
    snprintf(fun_name, l, "__slice_del");
    break;
  case TYPE_STRING:
    assert(0 && "Ermm what the sigma?");
    break;
  default:
    log_span(ptr->span,
             "error: type can't do len operation on '%s' \n",
             type_kind_name(arg_type->kind)
            );
    assert(0);
  }

  del_func = LLVMGetNamedFunction(lg->module, fun_name);

  if (!del_func) {
    del_func = LLVMAddFunction(lg->module, fun_name, del_type);
  }

  return LLVMBuildCall2(lg->builder, del_type, del_func, args, 1, "");


}

LLVMValueRef create_len(LLVMGenerator *lg, Ast *arg) {
  assert(arg->type->kind != TYPE_POINTER);
  Type *arg_type = arg->type;

  LLVMValueRef arr = generate_lvalue(lg, arg);
  LLVMValueRef args[] = { arr, };
  LLVMTypeRef param_types[] = {
    LLVMPointerType(LLVMInt8TypeInContext(lg->context), 0),
  };

  LLVMTypeRef len_type = LLVMFunctionType(lg->i64, param_types, 1, 0);
  LLVMValueRef len_func = NULL;
  int l = 32;
  char fun_name[l];
  switch (arg_type->kind) {
  case TYPE_ARRAY:
    if (!arg_type->Array.runtime_sized)
      return LLVMConstInt(lg->i64, arg_type->Array.length, 0);
  case TYPE_SLICE:
    snprintf(fun_name, l, "__slice_len");
    break;
  case TYPE_STRING:
    snprintf(fun_name, l, "__str_len");
    break;
  default:
    log_span(arg->span,
             "error: type can't do len operation on '%s' \n",
             type_kind_name(arg_type->kind)
            );
    assert(0);
  }

  len_func = LLVMGetNamedFunction(lg->module, fun_name);

  if (!len_func) {
    len_func = LLVMAddFunction(lg->module, fun_name, len_type);
  }

  return LLVMBuildCall2(lg->builder, len_type, len_func, args, 1, "");
}

LLVMValueRef create_append(LLVMGenerator *lg, Ast **parameters) {

  Ast *slice_ast = parameters[0];
  Ast *append_arg = parameters[1];

  LLVMValueRef value = create_stmt(lg, append_arg);


  LLVMTypeRef type = LLVMTypeOf(value);
  LLVMValueRef ptr = LLVMBuildAlloca(lg->builder, type, "value_to_append");

  LLVMBuildStore(lg->builder, value, ptr);
 

  LLVMValueRef arr = generate_lvalue(lg, slice_ast);

  LLVMValueRef args[] = {arr, ptr};

  LLVMTypeRef param_types[] = {
    LLVMPointerType(LLVMInt8TypeInContext(lg->context), 0),
    LLVMPointerType(LLVMInt8TypeInContext(lg->context), 0)
  };

  LLVMTypeRef append_type = LLVMFunctionType(
                                             LLVMVoidTypeInContext(lg->context),
                                             param_types,
                                             2,
                                             0
                                            );

  LLVMValueRef append_func =
    LLVMGetNamedFunction(lg->module, "append");

  if (!append_func) {
    append_func =
      LLVMAddFunction(lg->module, "append", append_type);
  }

  LLVMBuildCall2(
                 lg->builder,
                 append_type,
                 append_func,
                 args,
                 2,
                 ""
                );

  return NULL;
}

 
LLVMValueRef create_pop(LLVMGenerator *lg, Ast *ptr) {

  LLVMValueRef arr = generate_lvalue(lg, ptr);
  
  LLVMTypeRef element_type = get_llvm_type(lg, ptr->type->Pointer.base->Slice.element);
  LLVMValueRef result = LLVMBuildAlloca(lg->builder, element_type, "result");

  LLVMValueRef args[] = {arr, result};
  LLVMTypeRef param_types[] = {
    LLVMPointerType(LLVMInt8TypeInContext(lg->context), 0),
    LLVMPointerType(element_type, 0)
  };


  // get_llvm_type(lg, element_type)
  LLVMTypeRef pop_type =
    LLVMFunctionType(lg->i32,
                     param_types,
                     2,
                     0);

  LLVMValueRef pop_func =
    LLVMGetNamedFunction(lg->module, "__slice_pop");

  if (!pop_func) {
    pop_func =
      LLVMAddFunction(lg->module, "__slice_pop", pop_type);
  }


  LLVMBuildCall2(lg->builder, pop_type, pop_func, args, 2, "poped_success");
   
  // TODO: Check success and panic if the slice was empty.

  return LLVMBuildLoad2(lg->builder,
                        element_type,
                        result,
                        "pop_result");
}

LLVMValueRef create_builtincall(LLVMGenerator *lg, BuiltinCallExpr expr) {
  switch(expr.kind) {
  case BUILTIN_DEL:
    return create_del(lg, expr.parameters[0]);
  case BUILTIN_APPEND:
    return create_append(lg, expr.parameters);
  case BUILTIN_LEN:
    return create_len(lg, expr.parameters[0]);
  case BUILTIN_POP:
    return create_pop(lg, expr.parameters[0]);
  case BUILTIN_SIZEOF:
    return create_sizeof(lg, expr.parameters[0]->type);
  }
  assert(0);
}



LLVMValueRef build_assign(LLVMGenerator *lg, LLVMValueRef value, LLVMValueRef assigne, TypeKind type) {
  return LLVMBuildStore(lg->builder, value, assigne);
}

LLVMValueRef create_stmt(LLVMGenerator *lg, Ast *stmt) {
  print_ast(stmt, 0); 
  switch(stmt->kind) {
  case AST_ENUM_DECL        : assert(0); // TODO
  case AST_UNION_DECL       : assert(0); // TODO
  case AST_BLOCK            : return gen_block(lg, stmt->value.block_stmt);
  case AST_IF               : create_if(lg, stmt->value.if_stmt); return NULL;
  case AST_WHILE            : create_while(lg, stmt->value.while_stmt); return NULL;
  case AST_FOR              : create_for(lg, stmt->value.for_stmt); return NULL;
  case AST_EXPR_STMT        : assert(0); // TODO
  case AST_CHAR_LITERAL     : assert(0); // TODO
  case AST_BOOL_LITERAL     : return LLVMConstInt(LLVMInt1TypeInContext(lg->context), stmt->value.bool_expr.value ? 1 : 0, 0);
  case AST_DECL             : assert(0); // TODO
  case AST_CAST             : return create_cast(lg, stmt->value.cast_expr);
  case AST_BUILTINCALL      : return create_builtincall(lg, stmt->value.builtincall_expr);
  case AST_COMPOUND_LITERAL : assert(0); // TODO
  case AST_CALL             : return create_call(lg, stmt->value.call_expr);
  case AST_RETURN           : return create_stmt(lg, stmt->value.return_stmt.value);
  case AST_BINARY           : return create_binary(lg, stmt->value.binary_expr);
  case AST_INTEGER_LITERAL  : return create_int_literal(lg, stmt);
  case AST_FLOAT_LITERAL    : return create_float_literal(lg, stmt);
  case AST_ASSIGN           : return create_assign(lg, stmt->value.assign_expr);
  case AST_UNARY:
    UnaryExpr u = stmt->value.unary_expr;
    switch (u.operator) {
    case TOKEN_MINUS:
      return LLVMBuildNeg(lg->builder,
                          create_stmt(lg, u.operand),
                          "neg");
    case TOKEN_AMPER:
      return generate_lvalue(lg, u.operand);
    case TOKEN_STAR:
      // this will go down and load it
      break;
    default:
      assert(0);
    }
  case AST_INDEX:
  case AST_MEMBER:
    assert(stmt->type != NULL);
    if (stmt->value.member_expr.left->type->kind == TYPE_ARRAY &&
        !stmt->value.member_expr.left->type->Array.runtime_sized &&
        strcmp(stmt->value.member_expr.member, "len") == 0) {
      return LLVMConstInt(lg->i64,
                          stmt->value.member_expr.left->type->Array.length,
                          0);
    }
    //assert(stmt->type != NULL);
    return LLVMBuildLoad2(lg->builder,
                          get_llvm_type(lg, stmt->type),
                          generate_lvalue(lg, stmt),
                          "load"
                         );
  case AST_IDENTIFER: {
    print_ast(stmt, 0 );
    char *name = stmt->value.identifer_expr.value; 
    return LLVMBuildLoad2(lg->builder,
                          get_type(lg, name), // we use get_type becuase 
                          generate_lvalue(lg, stmt),
                          "load");
  }

  case AST_STRING_LITERAL   :
    String str = stmt->value.string_expr.value;
    remove_around_qoutes(&str.data);
    replace_escape_chars(str.data);

    size_t len = strlen(str.data);  // length AFTER quote/escape processing

    LLVMValueRef data = LLVMBuildGlobalString(lg->builder, str.data, "str");
    LLVMTypeRef  i64  = LLVMStructGetTypeAtIndex(lg->string, 1);
    LLVMValueRef fields[2] = { data, LLVMConstInt(i64, len, 0) };

    return LLVMConstNamedStruct(lg->string, fields, 2);
  case AST_VAR_DECL: {
    assert(stmt->type != NULL);

    char *name =
      stmt->value.variable_decl.left->value.identifer_expr.value;

    if (stmt->type->kind == TYPE_VOID) {
      log_span(stmt->value.variable_decl.initlizer->span, "error: Can't assign variable to type 'void'\n");
      assert(0);
    }
    Ast *initlizer = stmt->value.variable_decl.initlizer;

    LLVMTypeRef type = get_llvm_type(lg, stmt->type);
    LLVMValueRef var = NULL;

    if (stmt->type->kind == TYPE_SLICE) {
      var = LLVMBuildAlloca(lg->builder, type, "slice");
      var = init_slice(lg, stmt, var);
    } else if (stmt->type->kind == TYPE_ARRAY) {
      assert(stmt->value.variable_decl.type->value.array_type.size != NULL);
      print_ast(stmt->value.variable_decl.type->value.array_type.size, 0);

      LLVMValueRef size = create_stmt(lg, stmt->value.variable_decl.type->value.array_type.size);
      var = LLVMBuildArrayAlloca(lg->builder,
                                 get_llvm_type(lg, stmt->type->Array.element),
                                 size,
                                 "alfred");
    } else {
       var = LLVMBuildAlloca(lg->builder, type, name);
    }

    if (stmt->value.variable_decl.left->kind == AST_IDENTIFER) {
      save_type(lg, name, type);
      shput(lg->values, name, var);
    } else {assert(0);};


    if (initlizer != NULL) {
      LLVMValueRef value = create_stmt(lg, initlizer);
      assert(stmt->type != NULL);
      return build_assign(lg, value, var, stmt->type->kind);
    } else {
      if (lg->scurrent != NULL) {

        Symbol *var_symbol = symbol_lookup(lg->scurrent, name);
        if (var_symbol->type->kind != TYPE_STRUCT)
          return var;
        
        // TODO does this work if the struct is defined somewhere else?
        Symbol *struc = symbol_lookup(lg->scurrent, var_symbol->type->Struct.name);

        print_symbol(struc, 0);
        StructDecl decl = struc->node->value.struct_decl;

        for (int i = 0; i < arrlen(decl.members); i++) {
          if (decl.members[i]->value.variable_decl.initlizer != NULL) {
            LLVMValueRef initlizer = create_stmt(lg, decl.members[i]->value.variable_decl.initlizer);
            LLVMValueRef field_ptr = LLVMBuildStructGEP2(lg->builder, type, var, i, "id.param.ptr");
            LLVMBuildStore(lg->builder, initlizer, field_ptr);
          } else if (decl.members[i]->type->kind == TYPE_SLICE) {
            // if it is a slice we need to initlize it, allocate memory, set cap and length
            LLVMValueRef field_ptr =
                LLVMBuildStructGEP2(lg->builder, type, var, i, "id.param.ptr");
             init_slice(lg, decl.members[i], field_ptr);
          }
        }
      }
    }

    return var;
  }
  default:
    print_ast(stmt,0);
    assert(0);
  }
  return NULL;
}

LLVMValueRef gen_block(LLVMGenerator *lg, BlockStmt block) {
  SymbolTable *old_scope = lg->scurrent;
  if (block.scope != NULL)
    lg->scurrent = block.scope;

  push_value_scope(lg);

  LLVMValueRef result = NULL;
  bool returned = false;
  for (int i = 0; i < arrlen(block.stmts); i ++) {
    Ast* stmt = block.stmts[i];
    print_ast(stmt,4);
    result = create_stmt(lg, stmt);
    if (stmt->kind == AST_RETURN) {
      returned = true;
      break;
    }
  }

  pop_value_scope(lg);
  lg->scurrent = old_scope;
  return returned ? result : NULL;
}

LLVMTypeRef create_function_type(LLVMGenerator *lg, struct FunctionType func) {

  // the parameters
  size_t pl = arrlen(func.parameters);
  LLVMTypeRef *params = malloc(sizeof(LLVMTypeRef) * pl);
  for (int i = 0; i < pl; i++) {
    int abi_bits = func.is_extern ? struct_int_abi_bits(func.parameters[i]) : 0;
    if (abi_bits > 0) {
      params[i] = LLVMIntTypeInContext(lg->context, abi_bits);
    } else {
      params[i] = get_llvm_type(lg, func.parameters[i]);
    }
  }

  LLVMTypeRef ret_type = get_llvm_type(lg, func.return_type);
  if (func.is_extern) {
    int abi_bits = struct_int_abi_bits(func.return_type);
    if (abi_bits > 0) {
      ret_type = LLVMIntTypeInContext(lg->context, abi_bits);
    }
  }

  // create the type
  LLVMTypeRef fn_type = LLVMFunctionType(ret_type, params, pl, func.is_variadic);
  free(params);
  
  save_type(lg, func.name, fn_type);
  return fn_type;
}

LLVMValueRef create_function(LLVMGenerator *lg, Ast *ast) {
  assert(ast->type != NULL);
  struct FunctionType func = ast->type->Function;
  assert(func.name != NULL);
  
  assert(func.return_type != NULL);
  LLVMTypeRef fn_type = create_function_type(lg, func);
  // the function value
  LLVMValueRef function =
    LLVMAddFunction(
                    lg->module,
                    func.name,
                    fn_type
                   );

  // setting current function
  lg->current_function = function;

  // if the function has a body we should generate it
  if (ast->value.function_decl.body != NULL) {
    LLVMBasicBlockRef entry =
      LLVMAppendBasicBlockInContext(
                                    lg->context,
                                    function,
                                    "entry"
                                   );
    LLVMPositionBuilderAtEnd(lg->builder, entry);

    // give the parameters names
    size_t pl = arrlen(func.parameters);
    for (int i = 0; i < pl; i++) {
      LLVMValueRef a = LLVMGetParam(function, i);
      Ast* param = ast->value.function_decl.parameters[i];
      assert(param->kind == AST_VAR_DECL);
      assert(param->value.variable_decl.left->kind == AST_IDENTIFER);
      // TODO i think we need to change if its a string here
      char *name = param->value.variable_decl.left->value.identifer_expr.value;
      LLVMSetValueName2(a, name, 1);
      LLVMTypeRef type = get_llvm_type(lg, func.parameters[i]);
      LLVMValueRef ptr = LLVMBuildAlloca(lg->builder, type, name);
      LLVMBuildStore(lg->builder, a, ptr);

      shput(lg->values, name, ptr);
      save_type(lg, name, type);
    }

    LLVMValueRef ret = gen_block(lg, ast->value.function_decl.body->value.block_stmt);
    if(ret != NULL) {
      LLVMBuildRet(lg->builder, ret);
    } else {
      LLVMBuildRetVoid(lg->builder);
    }
  }

  return function;
}

LLVMTypeRef create_struct_decl(LLVMGenerator *lg, StructDecl decl) {
  debug_log("LLVM creating struct decl '%s'\n", decl.name);

  struct StructType struct_type = {0};
  struct_type.name = decl.name;
  struct_type.members = NULL;
  // TODO create initlization
  for (int i = 0; i < arrlen(decl.members); i++) {
    Member m = {0};

    if (decl.members[i]->value.variable_decl.initlizer != NULL) {
      print_ast(decl.members[i]->value.variable_decl.initlizer, 0);
    }

    m.name = strdup(decl.members[i]->value.variable_decl.left->value.identifer_expr.value);
    m.type = decl.members[i]->type;

    arrput(struct_type.members, m);
  }

  return create_struct_decl_type(lg, struct_type);
}


LLVMTypeRef create_struct_decl_type(LLVMGenerator *lg, struct StructType struc) {
  debug_log("LLVM creating struct decl '%s' type\n", struc.name);

  LLVMTypeRef struct_type = LLVMStructCreateNamed(lg->context, struc.name);
  LLVMTypeRef field_types[arrlen(struc.members)];
  for (size_t i = 0; i < arrlen(struc.members); i ++) {
    LLVMTypeRef llvm_type = get_llvm_type(lg, struc.members[i].type);
    field_types[i] = llvm_type;
  }


  LLVMStructSetBody(struct_type, field_types, arrlen(struc.members), 0);
  
  save_type(lg, struc.name, struct_type);
  return struct_type;
}


void create_entry_point(LLVMGenerator *lg, LLVMValueRef user_main, bool should_return) {
    LLVMTypeRef i32 = LLVMInt32TypeInContext(lg->context);

    // int main()
    LLVMTypeRef main_type = LLVMFunctionType(
        i32,
        NULL,
        0,
        false
    );

    LLVMValueRef entry = LLVMAddFunction(
        lg->module,
        "main",
        main_type
    );

    LLVMBasicBlockRef entry_block =
        LLVMAppendBasicBlockInContext(
            lg->context,
            entry,
            "entry"
        );

    LLVMPositionBuilderAtEnd(lg->builder, entry_block);

    // Call your language's main function.
    LLVMTypeRef user_main_type =
        LLVMGlobalGetValueType(user_main);

    LLVMValueRef ret = LLVMBuildCall2(
        lg->builder,
        user_main_type,
        user_main,
        NULL,
        0,
        should_return ? "ret" : ""
    );

    // Return success to the operating system.
    if (should_return) {
      LLVMBuildRet(lg->builder, ret);
    } else {
      LLVMValueRef default_return = LLVMConstInt(LLVMInt32TypeInContext(lg->context), 0, 0);
      LLVMBuildRet(lg->builder, default_return);
    }
}

LLVMTypeRef get_string_type(LLVMGenerator *lg) {
  
  struct StructType struc = {0};
  struc.name = "__string_struct__";
  struc.members = NULL;
  
  Member data = {0};
  data.name = strdup("data");
  data.type = malloc(sizeof(Type));
  data.type->kind = TYPE_POINTER;
  data.type->Pointer.base = malloc(sizeof(Type));
  data.type->Pointer.base->kind = TYPE_BYTE;
  
  Member len = {0};
  len.name = strdup("len");
  len.type = malloc(sizeof(Type));
  len.type->kind = TYPE_I64;

  arrput(struc.members, data);
  arrput(struc.members, len);
  
  return create_struct_decl_type(lg, struc);
}

LLVMTypeRef get_slice_type(LLVMGenerator *lg, Type *type) {
  
  struct StructType struc = {0};
  struc.name = "__slice_struct__";
  struc.members = NULL;
  
  Member data = {0};
  data.name = strdup("data");
  data.type = malloc(sizeof(Type));
  data.type->kind = TYPE_POINTER;
  data.type->Pointer.base = type->Slice.element;

  //data.type = type->Slice.element;
  
  Member len = {0};
  len.name = strdup("len");
  len.type = malloc(sizeof(Type));
  len.type->kind = TYPE_I64;

  // TODO add a type parameter?

  Member cap = {0};
  cap.name = strdup("cap");
  cap.type = malloc(sizeof(Type));
  cap.type->kind = TYPE_I64;

  Member element_size = {0};
  element_size.name = strdup("element_size");
  element_size.type = malloc(sizeof(Type));
  element_size.type->kind = TYPE_I64;


  arrput(struc.members, data);
  arrput(struc.members, len);
  arrput(struc.members, cap);
  arrput(struc.members, element_size);


  return create_struct_decl_type(lg, struc);
}

LLVMTypeRef get_slice_or_create(LLVMGenerator *lg, Type *type) {
  char key[256];

  TypeKind otype = TYPE_VOID;

  switch (type->kind) {
  case TYPE_POINTER: otype = type->Pointer.base->kind; break;
  case TYPE_ARRAY: otype = type->Array.element->kind; break;
  case TYPE_SLICE: otype = type->Slice.element->kind; break;
  default:
    assert(0);
  }
  snprintf(key, 256, "%s_%s", type_kind_name(type->kind),
           type_kind_name(otype));

  LLVMTypeRef slice_type = get_type(lg, key);

  if (slice_type == 0) {
    slice_type = get_slice_type(lg, type);
    //assert(0);
    save_type(lg, key, slice_type);
  }

  return slice_type;
}


char *gen_package(Package *package, SymbolTable *root) {
  LLVMContextRef context = LLVMContextCreate();

  LLVMModuleRef module =
    LLVMModuleCreateWithNameInContext(package->package.value, context);
  LLVMSetTarget(module, LLVMGetDefaultTargetTriple());
  LLVMBuilderRef builder =
    LLVMCreateBuilderInContext(context);

  // Setting up the llvm generator and defining types
  LLVMGenerator lg = {0};

  
  lg.context = context;
  lg.module = module;
  lg.builder = builder;
  lg.sroot = root;


  lg.bool_t = LLVMInt1TypeInContext(context);
  lg.byte = LLVMInt8TypeInContext(context);
  lg.i16 = LLVMInt16TypeInContext(context);
  lg.i32 = LLVMInt32TypeInContext(context);
  lg.i64 = LLVMInt64TypeInContext(context);

  lg.f32 = LLVMFloatTypeInContext(context);
  lg.f64 = LLVMDoubleTypeInContext(context);
  lg.string = get_string_type(&lg);
  
  lg.slices = NULL;
  
  lg.types = NULL;
  lg.values = NULL;

  sh_new_arena(lg.values);   // or sh_new_strdup(lg.values);
  sh_new_arena(lg.types);

  // Begin with generation the declerations in the package
  for(int i = 0; i < arrlen(package->declarations); i ++ ){

    switch(package->declarations[i]->kind) {
    case AST_FUNC_DECL:
      // here we update the current symboltable
      Symbol *func_symbol = symbol_lookup(lg.sroot, package->declarations[i]->value.function_decl.name);
      lg.scurrent = func_symbol->scope;

      LLVMValueRef func = create_function(&lg, package->declarations[i]);

      lg.current_function = NULL;

      if (strcmp(package->declarations[i]->value.function_decl.name, "main") == 0) {
        bool should_return = false;
        create_entry_point(&lg, func, should_return);
      }

      break;
    case AST_STRUCT_DECL:
      create_struct_decl(&lg, package->declarations[i]->value.struct_decl);
      break;
    default:
      break;
    }
  }


  char *ir =
    LLVMPrintModuleToString(module);
  debug_log("%s\n", ir);

  char *error = NULL;

  size_t ns = strlen(package->package.value)+sizeof(".ll");
  char *name = malloc(ns);
  snprintf(name, ns, "%s.ll", package->package.value);

  printf("---> %s\n", name);
  if (LLVMPrintModuleToFile(module, name, &error)) {
    fprintf(stderr, "Failed to write LLVM IR: %s\n", error);
    LLVMDisposeMessage(error);
  }

  LLVMDisposeMessage(ir);
  LLVMDisposeBuilder(builder);
  LLVMDisposeModule(module);
  LLVMContextDispose(context);

  return name;
}
