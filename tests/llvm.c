#include "minunit.h"
#include "../src/lexer.h"
#include "../src/parser.h"
#include "../src/symbol_table.h"
#include "../src/type_resolver.h"
#include "../src/llvm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Compile a single package through the real pipeline and return the
   generated LLVM IR as a heap-allocated string. The temporary .ll file is
   removed after it is read. */
static char *compile_to_ir(const char *src) {
  Lexer lexer = {0};
  lexer.bytes = (char *)src;
  lexer.bytes_length = strlen(src);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);

  Parser p = {0};
  p.tokens = tokens;
  Package *package = parse_package(&p);

  SymbolTable root = {0};
  SymbolTable *pkg =
    symbol_table_package(&root, package, package->package.value);

  TypeResolver resolver = {0};
  resolver.resolve_expr = false;
  resolver.scope = pkg;
  symbol_table_resolve_types(&resolver, pkg);

  resolver.resolve_expr = true;
  resolver.scope = &root;
  type_check_package(&resolver, package);

  char *filename = gen_package(package, pkg);
  FILE *f = fopen(filename, "rb");
  if (f == NULL) {
    free(filename);
    return NULL;
  }

  fseek(f, 0, SEEK_END);
  long len = ftell(f);
  fseek(f, 0, SEEK_SET);

  char *ir = malloc((size_t)len + 1);
  size_t read = fread(ir, 1, (size_t)len, f);
  ir[read] = '\0';
  fclose(f);
  remove(filename);
  free(filename);
  return ir;
}

MU_TEST(test_codegen_signed_division) {
  char *ir = compile_to_ir(
    "package signed_codegen;\n"
    "func divide(a: i32, b: i32): i32 {\n"
    "  return a / b;\n"
    "}\n");

  mu_check(ir != NULL);
  mu_check(strstr(ir, "sdiv i32") != NULL);
  mu_check(strstr(ir, "udiv i32") == NULL);
  free(ir);
}

/* PENDING: create_binary() has unsigned branches behind `is_u`, but `is_u`
   is hardcoded to false and convert_type() erases unsignedness by mapping
   u8/u16/u32/u64 to TYPE_BYTE/TYPE_I16/TYPE_I32/TYPE_I64. Enable once
   unsigned types survive type checking and lower to unsigned instructions. */
MU_TEST(test_codegen_unsigned_division) {
  char *ir = compile_to_ir(
    "package unsigned_div_codegen;\n"
    "func divide(a: u32, b: u32): u32 {\n"
    "  return a / b;\n"
    "}\n");

  mu_check(ir != NULL);
  mu_check(strstr(ir, "udiv i32") != NULL);
  mu_check(strstr(ir, "sdiv i32") == NULL);
  free(ir);
}

/* PENDING: same gap as test_codegen_unsigned_division(); unsigned
   comparisons currently lower to signed icmp predicates. The return type
   is u32 instead of bool because comparison expressions are not typed as
   bool yet, which would fail before reaching codegen. */
MU_TEST(test_codegen_unsigned_comparisons) {
  char *ir = compile_to_ir(
    "package unsigned_cmp_codegen;\n"
    "func less(a: u32, b: u32): u32 { return a < b; }\n"
    "func greater(a: u32, b: u32): u32 { return a > b; }\n"
    "func less_eq(a: u32, b: u32): u32 { return a <= b; }\n"
    "func greater_eq(a: u32, b: u32): u32 { return a >= b; }\n");

  mu_check(ir != NULL);
  mu_check(strstr(ir, "icmp ult i32") != NULL);
  mu_check(strstr(ir, "icmp ugt i32") != NULL);
  mu_check(strstr(ir, "icmp ule i32") != NULL);
  mu_check(strstr(ir, "icmp uge i32") != NULL);
  mu_check(strstr(ir, "icmp slt i32") == NULL);
  mu_check(strstr(ir, "icmp sgt i32") == NULL);
  mu_check(strstr(ir, "icmp sle i32") == NULL);
  mu_check(strstr(ir, "icmp sge i32") == NULL);
  free(ir);
}

/* PENDING: cast_int_to_int() always emits sext when widening, even when
   the source type is unsigned; it needs zero extension for unsigned
   sources. */
MU_TEST(test_codegen_unsigned_widening_cast) {
  char *ir = compile_to_ir(
    "package unsigned_cast_codegen;\n"
    "func widen(a: u8): u32 {\n"
    "  return cast(u32)a;\n"
    "}\n");

  mu_check(ir != NULL);
  mu_check(strstr(ir, "zext i8") != NULL);
  mu_check(strstr(ir, "sext i8") == NULL);
  free(ir);
}

/* PENDING: cast_int_to_float() always emits sitofp; unsigned sources
   should use uitofp. */
MU_TEST(test_codegen_unsigned_int_to_float) {
  char *ir = compile_to_ir(
    "package unsigned_float_codegen;\n"
    "func to_f64(a: u32): f64 {\n"
    "  return cast(f64)a;\n"
    "}\n");

  mu_check(ir != NULL);
  mu_check(strstr(ir, "uitofp i32") != NULL);
  mu_check(strstr(ir, "sitofp i32") == NULL);
  free(ir);
}

/* A declaration inside a while body must resolve and generate code in its
   own block scope. */
/* Casting an integer to a float must not enter the integer-to-integer
   conversion path. */
MU_TEST(test_codegen_int_to_float_cast) {
  char *ir = compile_to_ir(
    "package int_float_cast_codegen;\n"
    "func to_f32(x: i32): f32 { return cast(f32)x; }\n");

  mu_check(ir != NULL);
  mu_check(strstr(ir, "sitofp i32") != NULL);
  mu_check(strstr(ir, "fsub") == NULL);
  free(ir);
}

MU_TEST(test_codegen_negative_integers) {
  char *ir = compile_to_ir(
    "package negative_integer_codegen;\n"
    "func literal(): i32 { return -1; }\n"
    "func variable(x: i32): i32 { return -x; }\n"
    "func double_negative(x: i32): i32 { return --x; }\n"
    "func arithmetic(x: i32): i32 { return -x + 5; }\n"
    "func subtraction(x: i32): i32 { return 5 - -x; }\n");

  mu_check(ir != NULL);
  mu_check(strstr(ir, "ret i32 -1") != NULL);
  mu_check(strstr(ir, "sub i32 0, %load") != NULL);
  mu_check(strstr(ir, "%neg2") != NULL);
  mu_check(strstr(ir, "add i32 %neg, 5") != NULL);
  mu_check(strstr(ir, "sub i32 5, %neg") != NULL);
  free(ir);
}

/* PENDING: LLVMBuildNeg() only accepts integer operands, so unary minus on
   floating-point values currently emits invalid `sub float ...`. Enable once
   create_stmt() uses a floating-point negation for TYPE_F32/TYPE_F64. */
MU_TEST(test_codegen_negative_float) {
  char *ir = compile_to_ir(
    "package negative_float_codegen;\n"
    "func negate(x: f32): f32 { return -x; }\n");

  mu_check(ir != NULL);
  mu_check(strstr(ir, "fsub float") != NULL);
  free(ir);
}

MU_TEST(test_codegen_while_block_local) {
  char *ir = compile_to_ir(
    "package while_block_codegen;\n"
    "func main(): i32 {\n"
    "  i := 0;\n"
    "  total := 0;\n"
    "  while i < 3 {\n"
    "    step := 2;\n"
    "    total += step;\n"
    "    i += 1;\n"
    "  }\n"
    "  return total;\n"
    "}\n");

  mu_check(ir != NULL);
  mu_check(strstr(ir, "while.body") != NULL);
  mu_check(strstr(ir, "%step") != NULL);
  free(ir);
}

MU_TEST(test_codegen_for_loop) {
  char *ir = compile_to_ir(
    "package for_loop_codegen;\n"
    "func main(): i32 {\n"
    "  total := 0;\n"
    "  for (i := 0; i < 3; i += 1) {\n"
    "    total += i;\n"
    "  }\n"
    "  return total;\n"
    "}\n");

  mu_check(ir != NULL);
  mu_check(strstr(ir, "for.cond") != NULL);
  mu_check(strstr(ir, "for.body") != NULL);
  mu_check(strstr(ir, "for.end") != NULL);
  mu_check(strstr(ir, "%i") != NULL);
  free(ir);
}

MU_TEST(test_codegen_for_loop_body_local) {
  char *ir = compile_to_ir(
    "package for_loop_local_codegen;\n"
    "func main(): i32 {\n"
    "  total := 0;\n"
    "  for (i := 0; i < 3; i += 1) {\n"
    "    step := 2;\n"
    "    total += step;\n"
    "  }\n"
    "  return total;\n"
    "}\n");

  mu_check(ir != NULL);
  mu_check(strstr(ir, "for.body") != NULL);
  mu_check(strstr(ir, "%step") != NULL);
  free(ir);
}

MU_TEST_SUITE(test_suite_llvm) {
  MU_RUN_TEST(test_codegen_signed_division);
  MU_RUN_TEST(test_codegen_int_to_float_cast);
  MU_RUN_TEST(test_codegen_negative_integers);
  MU_RUN_TEST(test_codegen_while_block_local);
  MU_RUN_TEST(test_codegen_for_loop);
  MU_RUN_TEST(test_codegen_for_loop_body_local);

  /* Pending until unary minus lowers to floating-point negation. */
  (void)test_codegen_negative_float;

  /* Pending until unsigned types are represented and lowered. Referenced
     so they keep being compiled while they are disabled. */
  (void)test_codegen_unsigned_division;
  (void)test_codegen_unsigned_comparisons;
  (void)test_codegen_unsigned_widening_cast;
  (void)test_codegen_unsigned_int_to_float;
}
