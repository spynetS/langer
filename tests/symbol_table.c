#include "minunit.h"
#include "../src/lexer.h"
#include "../src/utils.h"
#include "../src/parser.h"
#include "../src/symbol_table.h"

#include <string.h>
#include <stdio.h>
#include <stdbool.h>

Package *get_package_file(const char* val) {
  Lexer lexer = {0};
  size_t size = 0;
  lexer.bytes = read_file(val, &size);
  lexer.bytes_length = size;

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);


  Parser p = {0};
  p.tokens = tokens;

  Package *package = parse_package(&p);
  return package;
}

Package *get_package_str(const char* val) {
  Lexer lexer = {0};
  lexer.bytes = (char*)val;
  lexer.bytes_length = strlen(val);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);


  Parser p = {0};
  p.tokens = tokens;

  Package *package = parse_package(&p);
  return package;
}


MU_TEST(test_sym_var) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "a: i16;\n"
    "b := 10;\n"
    "c: f64;\n"
                                             ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;

  mu_check(pkg->symbols[0]->kind == SYMBOL_VARIABLE);
  mu_check(pkg->symbols[0]->type->kind == TYPE_I16);

  mu_check(pkg->symbols[1]->kind == SYMBOL_VARIABLE);
  mu_check(pkg->symbols[1]->type->kind == TYPE_I32);

  mu_check(pkg->symbols[2]->kind == SYMBOL_VARIABLE);
  mu_check(pkg->symbols[2]->type->kind == TYPE_F64);
}

MU_TEST(test_sym_unsigned_var) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "a: u8;\n"
    "b: u16;\n"
    "c: u32;\n"
    "d: u64;\n"
                                             ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;

  /* Unsigned types currently share the signed storage kinds of the same
     width. */
  mu_check(pkg->symbols[0]->kind == SYMBOL_VARIABLE);
  mu_check(pkg->symbols[0]->type != NULL);
  mu_check(pkg->symbols[0]->type->kind == TYPE_BYTE);

  mu_check(pkg->symbols[1]->kind == SYMBOL_VARIABLE);
  mu_check(pkg->symbols[1]->type != NULL);
  mu_check(pkg->symbols[1]->type->kind == TYPE_I16);

  mu_check(pkg->symbols[2]->kind == SYMBOL_VARIABLE);
  mu_check(pkg->symbols[2]->type != NULL);
  mu_check(pkg->symbols[2]->type->kind == TYPE_I32);

  mu_check(pkg->symbols[3]->kind == SYMBOL_VARIABLE);
  mu_check(pkg->symbols[3]->type != NULL);
  mu_check(pkg->symbols[3]->type->kind == TYPE_I64);
}

/* PENDING: convert_type() currently maps u8/u16/u32/u64 onto the signed
   TypeKinds of the same width, so unsignedness is lost before codegen and
   casts. Enable once TypeKind has distinct unsigned kinds. */
MU_TEST(test_sym_unsigned_distinct_types) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "a: u8;\n"
    "b: u16;\n"
    "c: u32;\n"
    "d: u64;\n"
                                             ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;

  mu_check(pkg->symbols[0]->type->kind != TYPE_BYTE);
  mu_check(pkg->symbols[1]->type->kind != TYPE_I16);
  mu_check(pkg->symbols[2]->type->kind != TYPE_I32);
  mu_check(pkg->symbols[3]->type->kind != TYPE_I64);
}

/* PENDING: resolve_var_decl() replaces the declared type with common_type()
   of the declared type and the initializer. Since integer literals are
   always TYPE_I32, `a: u8 = 1` currently resolves `a` to TYPE_I32 instead
   of preserving the declared u8 type. */
MU_TEST(test_sym_unsigned_initializer_keeps_declared_type) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "a: u8 = 1;\n"
                                             ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;
  mu_check(pkg->symbols[0]->type->kind == TYPE_BYTE);
}

MU_TEST(test_sym_var_inferred_types) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "a := 10;\n"
    "b := 10.0;\n"
    "c := true;\n"
                                             ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;

  mu_check(pkg->symbols[0]->type->kind == TYPE_I32);
  mu_check(pkg->symbols[1]->type->kind == TYPE_F32);
  mu_check(pkg->symbols[2]->type->kind == TYPE_BOOL);
}

MU_TEST(test_sym_struct) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "struct Person {\n"
    "  age: int;\n"
    "height: f64;\n"
    "}"
  ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;
  Symbol *person = pkg->symbols[0];

  //mu_check(person->kind == SYMBOL_TYPE);
  mu_check(person->type != NULL);
  mu_check(person->type->kind == TYPE_STRUCT);
  // TODO check members
  /* mu_check(person->scope != NULL); */
  /* mu_check(person->scope->symbols[0]->kind == SYMBOL_FIELD); */
  /* mu_check(person->scope->symbols[0]->type->kind == TYPE_I32); */

  /* mu_check(person->scope->symbols[1]->kind == SYMBOL_FIELD); */
  /* mu_check(person->scope->symbols[1]->type->kind == TYPE_F64 ); */
}

MU_TEST(test_sym_func) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "func main(a: int, b: i16): f64 {\n"
    "  c: int = 10;\n"
    "}"
  ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;
  Symbol *main = pkg->symbols[0];

  mu_check(main->kind == SYMBOL_FUNCTION);
  mu_check(main->type != NULL);
  mu_check(main->type->kind == TYPE_FUNCTION);

  Type *func = main->type;

  mu_check(func->Function.return_type->kind == TYPE_F64);

  mu_check(func->Function.parameters[0]->kind == TYPE_I32);
  mu_check(func->Function.parameters[1]->kind == TYPE_I16);

  mu_check(main->scope != NULL);
}

MU_TEST(test_sym_func_parameters) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "func add(a: int, b: i16): i64 {\n"
    "}"
  ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;
  Symbol *func = pkg->symbols[0];

  mu_check(func->kind == SYMBOL_FUNCTION);
  mu_check(func->type->kind == TYPE_FUNCTION);

  // Function type
  mu_check(func->type->Function.parameters[0]->kind == TYPE_I32);
  mu_check(func->type->Function.parameters[1]->kind == TYPE_I16);
  mu_check(func->type->Function.return_type->kind == TYPE_I64);

  // Parameter symbols
  mu_check(func->scope != NULL);

  mu_check(func->scope->symbols[0]->kind == SYMBOL_PARAMETER);
  mu_check(strcmp(func->scope->symbols[0]->key, "a") == 0);
  mu_check(func->scope->symbols[0]->type->kind == TYPE_I32);

  mu_check(func->scope->symbols[1]->kind == SYMBOL_PARAMETER);
  mu_check(strcmp(func->scope->symbols[1]->key, "b") == 0);
  mu_check(func->scope->symbols[1]->type->kind == TYPE_I16);
}


MU_TEST(test_sym_func_body) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "func main(): int {\n"
    "  a: i16;\n"
    "  b: f64;\n"
    "  }\n"
  ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;
  Symbol *func = pkg->symbols[0];

  mu_check(func->kind == SYMBOL_FUNCTION);
  mu_check(func->scope != NULL);

  mu_check(func->scope->symbols[0]->kind == SYMBOL_VARIABLE);
  mu_check(func->scope->symbols[0]->type->kind == TYPE_I16);

  mu_check(func->scope->symbols[1]->kind == SYMBOL_VARIABLE);
  mu_check(func->scope->symbols[1]->type->kind == TYPE_F64);
}

MU_TEST(test_sym_pointer) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "a: *int;\n"
  ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  Symbol *a = root.symbols[0]->scope->symbols[0];
  
  mu_check(a->type->kind == TYPE_POINTER);
  mu_check(a->type->Pointer.base != NULL);
  mu_check(a->type->Pointer.base->kind == TYPE_I32);
}

MU_TEST(test_sym_pointer_to_pointer) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "a: **i16;\n"
  ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  Type *type = root.symbols[0]->scope->symbols[0]->type;

  mu_check(type->kind == TYPE_POINTER);
  mu_check(type->Pointer.base != NULL);
  mu_check(type->Pointer.base->kind == TYPE_POINTER);
  mu_check(type->Pointer.base->Pointer.base != NULL);
  mu_check(type->Pointer.base->Pointer.base->kind == TYPE_I16);
}

MU_TEST(test_sym_array) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "a: [10]int;\n"
  ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  Symbol *a = root.symbols[0]->scope->symbols[0];

  mu_check(a->type->kind == TYPE_ARRAY);
  mu_check(a->type->Array.length == 10);
  mu_check(a->type->Array.element != NULL);
  mu_check(a->type->Array.element->kind == TYPE_I32);
}

MU_TEST(test_sym_pointer_array) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "a: [10]*i16;\n"
  ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  Type *type = root.symbols[0]->scope->symbols[0]->type;

  mu_check(type->kind == TYPE_ARRAY);
  mu_check(type->Array.length == 10);

  mu_check(type->Array.element->kind == TYPE_POINTER);
  mu_check(type->Array.element->Pointer.base->kind == TYPE_I16);
}

MU_TEST(test_sym_named_struct_reference) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "struct Person {\n"
    "  age: int;\n"
    "}\n"
    "func foo(p: Person): Person {\n"
    "}\n"
  ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;

  Symbol *person = pkg->symbols[0];
  Symbol *foo = pkg->symbols[1];

  mu_check(person->type->kind == TYPE_STRUCT);
  mu_check(foo->type->kind == TYPE_FUNCTION);

  Type *func = foo->type;

  mu_check(func->Function.parameters[0]->kind == TYPE_STRUCT);
  mu_check(func->Function.return_type->kind == TYPE_STRUCT);

  //If named type references resolve to the canonical Type:
  mu_check(func->Function.parameters[0] == person->type);
  mu_check(func->Function.return_type == person->type);
}

MU_TEST(test_sym_scope_tree) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "struct Person {\n"
    "  age: int;\n"
    "}\n"
    "func main(x: int): void {\n"
    "  y: i16;\n"
    "}"
  ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  mu_check(root.symbols[0]->kind == SYMBOL_PACKAGE);

  Symbol *pkg = root.symbols[0];

  //mu_check(pkg->scope != NULL);
  mu_check(pkg->scope->symbols[0]->kind == SYMBOL_TYPE);
  mu_check(pkg->scope->symbols[1]->kind == SYMBOL_FUNCTION);

  Symbol *person = pkg->scope->symbols[0];
  Symbol *main = pkg->scope->symbols[1];

  mu_check(strcmp(person->key, "Person") == 0);
  mu_check(person->type->kind == TYPE_STRUCT);

  // MAYBE structs unions and enums should have a scope
  // where their symbols are stored?

  //mu_check(person->scope != NULL);
  /* mu_check(person->scope->symbols[0]->kind == SYMBOL_FIELD); */

  mu_check(main->scope != NULL);
  mu_check(main->scope->symbols[0]->kind == SYMBOL_PARAMETER);
  mu_check(main->scope->symbols[1]->kind == SYMBOL_VARIABLE);
}

MU_TEST(test_sym_type_checking) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "struct Person {\n"
    "  age: int;\n"
    "}\n"
    "func main(x: int): void {\n"
    "  y: i16;\n"
    "}"
  ),"package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;

  symbol_table_resolve_types(&resolver, &root);

  Symbol *pkg = root.symbols[0];

  mu_check(pkg->kind == SYMBOL_PACKAGE);
  mu_check(pkg->scope != NULL);

  Symbol *person = pkg->scope->symbols[0];
  Symbol *main = pkg->scope->symbols[1];

  /* struct Person */
  mu_check(person->kind == SYMBOL_TYPE);
  mu_check(person->type != NULL);

  /* func main */
  mu_check(main->kind == SYMBOL_FUNCTION);
  mu_check(main->type != NULL);

  /* main(x: int): void */
  mu_check(main->scope != NULL);

  Symbol *param = main->scope->symbols[0];
  Symbol *variable = main->scope->symbols[1];

  /* x: int */
  mu_check(param->kind == SYMBOL_PARAMETER);
  mu_check(param->type != NULL);
  mu_check(param->type->kind == TYPE_I32);

  /* y: i16 */
  mu_check(variable->kind == SYMBOL_VARIABLE);
  mu_check(variable->type != NULL);
  mu_check(variable->type->kind == TYPE_I16);
}


/* An unresolvable call is reported by resolve_call() with log_span() followed
   by assert(false), which kills the process -- so the diagnostic itself can't
   be asserted on from here. What *is* checkable is that building the symbol
   table never invents a symbol for the callee. */
MU_TEST(test_undefined_call) {
  SymbolTable root = {0};

  symbol_table_package(&root, get_package_str(
    "package main;\n"
    "func main(x: int): void {\n"
    "  foo()\n"
    "}"
  ),"package main");

  SymbolTable *pkg = root.symbols[0]->scope;

  mu_check(symbol_lookup(pkg, "main") != NULL);
  mu_check(symbol_lookup(pkg, "foo") == NULL);

  Symbol *main = symbol_lookup(pkg, "main");
  mu_check(main->scope != NULL);
  mu_check(symbol_lookup(main->scope, "foo") == NULL);
}

/* End-to-end smoke test over a real source file: lex -> parse -> symbol table
   -> type resolution. Relies on meson's workdir being the project source root.
   fibonacci.l is used because it has no imports, so it needs none of the
   package-loading logic that lives in main.c. */
MU_TEST(test_sym_example_file) {
  Package *package = get_package_file("examples/fibonacci.l");
  mu_check(package != NULL);

  SymbolTable root = {0};
  symbol_table_package(&root, package, "package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  mu_check(root.symbols[0]->kind == SYMBOL_PACKAGE);
  SymbolTable *pkg = root.symbols[0]->scope;

  Symbol *printf_sym = symbol_lookup(pkg, "printf");
  mu_check(printf_sym != NULL);
  mu_check(printf_sym->kind == SYMBOL_FUNCTION);
  mu_check(printf_sym->node->value.function_decl.is_extern == true);

  Symbol *main = symbol_lookup(pkg, "main");
  mu_check(main != NULL);
  mu_check(main->kind == SYMBOL_FUNCTION);
  mu_check(main->type->kind == TYPE_FUNCTION);
  mu_check(main->type->Function.return_type->kind == TYPE_I32);

  /* n, i, t1, t2, nextTerm all live in main's scope */
  mu_check(main->scope != NULL);
  mu_check(symbol_lookup(main->scope, "n")->type->kind == TYPE_I32);
  mu_check(symbol_lookup(main->scope, "i")->type->kind == TYPE_I32);
  mu_check(symbol_lookup(main->scope, "nextTerm")->type->kind == TYPE_F64);
}

MU_TEST(test_sym_while_block_scope) {
  const char *src =
    "package main;\n"
    "func main(): void {\n"
    "  i := 0;\n"
    "  while i < 10 {\n"
    "    age := 10;\n"
    "    i += 1;\n"
    "  }\n"
    "}";

  Package *package = get_package_str(src);
  SymbolTable root = {0};
  symbol_table_package(&root, package, "package main");

  TypeResolver resolver = {0};
  resolver.resolve_expr = false;
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;
  Symbol *main = symbol_lookup(pkg, "main");
  mu_check(main != NULL);
  mu_check(symbol_lookup(main->scope, "age") == NULL);

  Ast *body = package->declarations[0]->value.function_decl.body;
  mu_check(body != NULL);
  mu_check(body->kind == AST_BLOCK);
  mu_check(body->value.block_stmt.scope == main->scope);
  mu_check(arrlen(body->value.block_stmt.stmts) == 2);

  Ast *while_stmt = body->value.block_stmt.stmts[1];
  mu_check(while_stmt->kind == AST_WHILE);
  Ast *while_block = while_stmt->value.while_stmt.block;
  mu_check(while_block != NULL && while_block->kind == AST_BLOCK);

  SymbolTable *while_scope = while_block->value.block_stmt.scope;
  mu_check(while_scope != NULL);
  mu_check(while_scope->parent == main->scope);

  Symbol *age = symbol_lookup(while_scope, "age");
  mu_check(age != NULL);
  mu_check(age->kind == SYMBOL_VARIABLE);
  mu_check(age->type != NULL);
  mu_check(age->type->kind == TYPE_I32);

  resolver.resolve_expr = true;
  resolver.scope = &root;
  type_check_package(&resolver, package);
}

MU_TEST(test_sym_for_loop_scope) {
  const char *src =
    "package main;\n"
    "func main(n: int): void {\n"
    "  sum := 0;\n"
    "  for (i := 0; i < n; i += 1) {\n"
    "    step := 1;\n"
    "    sum += step;\n"
    "  }\n"
    "}";

  Package *package = get_package_str(src);
  SymbolTable root = {0};
  symbol_table_package(&root, package, "package main");

  TypeResolver resolver = {0};
  resolver.resolve_expr = false;
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;
  Symbol *main = symbol_lookup(pkg, "main");
  mu_check(main != NULL);
  mu_check(main->scope != NULL);

  Ast *func_body = package->declarations[0]->value.function_decl.body;
  mu_check(func_body != NULL);
  mu_check(arrlen(func_body->value.block_stmt.stmts) == 2);

  Ast *for_stmt = func_body->value.block_stmt.stmts[1];
  mu_check(for_stmt->kind == AST_FOR);

  ForStmt *fs = &for_stmt->value.for_stmt;
  mu_check(fs->type == FOR_C_STYLE);
  mu_check(fs->scope != NULL);
  mu_check(fs->scope->parent == main->scope);

  /* The loop variable belongs to the for scope, not the function scope. */
  mu_check(symbol_lookup(main->scope, "i") == NULL);
  Symbol *i = symbol_lookup(fs->scope, "i");
  mu_check(i != NULL);
  mu_check(i->kind == SYMBOL_VARIABLE);
  mu_check(i->type != NULL);
  mu_check(i->type->kind == TYPE_I32);

  /* Outer variables and parameters are reachable through the parent link. */
  mu_check(symbol_lookup(fs->scope, "sum") == symbol_lookup(main->scope, "sum"));
  mu_check(symbol_lookup(fs->scope, "n") == symbol_lookup(main->scope, "n"));

  Ast *loop_body = fs->as.c_style.body;
  mu_check(loop_body != NULL && loop_body->kind == AST_BLOCK);
  SymbolTable *body_scope = loop_body->value.block_stmt.scope;
  mu_check(body_scope != NULL);
  mu_check(body_scope->parent == fs->scope);

  Symbol *step = symbol_lookup(body_scope, "step");
  mu_check(step != NULL);
  mu_check(step->kind == SYMBOL_VARIABLE);
  mu_check(step->type != NULL);
  mu_check(step->type->kind == TYPE_I32);
  mu_check(symbol_lookup(body_scope, "i") == i);
  mu_check(symbol_lookup(main->scope, "step") == NULL);

  resolver.resolve_expr = true;
  resolver.scope = &root;
  type_check_package(&resolver, package);
}

MU_TEST(test_sym_for_loop_shadows_outer_var) {
  const char *src =
    "package main;\n"
    "func main(): void {\n"
    "  i := 10;\n"
    "  for (i := 0; i < 3; i += 1) {\n"
    "  }\n"
    "}";

  Package *package = get_package_str(src);
  SymbolTable root = {0};
  symbol_table_package(&root, package, "package main");

  TypeResolver resolver = {0};
  resolver.resolve_expr = false;
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;
  Symbol *main = symbol_lookup(pkg, "main");
  mu_check(main != NULL);
  mu_check(main->scope != NULL);

  Ast *func_body = package->declarations[0]->value.function_decl.body;
  Ast *for_stmt = func_body->value.block_stmt.stmts[1];
  mu_check(for_stmt->kind == AST_FOR);

  ForStmt *fs = &for_stmt->value.for_stmt;
  mu_check(fs->scope != NULL);

  Symbol *outer = symbol_lookup(main->scope, "i");
  Symbol *inner = symbol_lookup(fs->scope, "i");
  mu_check(outer != NULL);
  mu_check(inner != NULL);
  mu_check(inner != outer);
  mu_check(outer->type != NULL && outer->type->kind == TYPE_I32);
  mu_check(inner->type != NULL && inner->type->kind == TYPE_I32);

  resolver.resolve_expr = true;
  resolver.scope = &root;
  type_check_package(&resolver, package);
}

MU_TEST(test_sym_anonymous_blocks_do_not_collide) {
  Package *package = get_package_str(
    "package main;\n"
    "func main(): void {\n"
    "  {\n"
    "    a := 1;\n"
    "  }\n"
    "  {\n"
    "    b := 2;\n"
    "  }\n"
    "}");

  SymbolTable root = {0};
  symbol_table_package(&root, package, "package main");

  TypeResolver resolver = {0};
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  Ast *body = package->declarations[0]->value.function_decl.body;
  mu_check(arrlen(body->value.block_stmt.stmts) == 2);

  Ast *first = body->value.block_stmt.stmts[0];
  Ast *second = body->value.block_stmt.stmts[1];
  mu_check(first->kind == AST_BLOCK);
  mu_check(second->kind == AST_BLOCK);

  SymbolTable *first_scope = first->value.block_stmt.scope;
  SymbolTable *second_scope = second->value.block_stmt.scope;
  mu_check(first_scope != NULL);
  mu_check(second_scope != NULL);
  mu_check(first_scope != second_scope);

  mu_check(symbol_lookup(first_scope, "a") != NULL);
  mu_check(symbol_lookup(first_scope, "b") == NULL);
  mu_check(symbol_lookup(second_scope, "b") != NULL);
  mu_check(symbol_lookup(second_scope, "a") == NULL);

  resolver.resolve_expr = true;
  resolver.scope = &root;
  type_check_package(&resolver, package);
}

MU_TEST(test_sym_if_else_block_scopes) {
  Package *package = get_package_str(
    "package main;\n"
    "func main(x: bool): void {\n"
    "  if x {\n"
    "    a := 1;\n"
    "  } else {\n"
    "    b := 2;\n"
    "  }\n"
    "}");

  SymbolTable root = {0};
  symbol_table_package(&root, package, "package main");

  TypeResolver resolver = {0};
  resolver.resolve_expr = false;
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  Ast *body = package->declarations[0]->value.function_decl.body;
  mu_check(arrlen(body->value.block_stmt.stmts) == 1);

  Ast *if_stmt = body->value.block_stmt.stmts[0];
  mu_check(if_stmt->kind == AST_IF);

  Ast *if_body = if_stmt->value.if_stmt.body;
  Ast *else_body = if_stmt->value.if_stmt.else_body;
  mu_check(if_body != NULL && if_body->kind == AST_BLOCK);
  mu_check(else_body != NULL && else_body->kind == AST_BLOCK);

  SymbolTable *if_scope = if_body->value.block_stmt.scope;
  SymbolTable *else_scope = else_body->value.block_stmt.scope;
  mu_check(if_scope != NULL);
  mu_check(else_scope != NULL);
  mu_check(if_scope != else_scope);
  mu_check(symbol_lookup(if_scope, "a") != NULL);
  mu_check(symbol_lookup(if_scope, "b") == NULL);
  mu_check(symbol_lookup(else_scope, "b") != NULL);
  mu_check(symbol_lookup(else_scope, "a") == NULL);

  resolver.resolve_expr = true;
  resolver.scope = &root;
  type_check_package(&resolver, package);
}

MU_TEST(test_sym_negative_numbers) {
  Package *package = get_package_str(
    "package main;\n"
    "func main(): i32 {\n"
    "  a := -1;\n"
    "  b := -a;\n"
    "  return b;\n"
    "}");

  SymbolTable root = {0};
  symbol_table_package(&root, package, "package main");

  TypeResolver resolver = {0};
  resolver.resolve_expr = false;
  resolver.scope = &root;
  symbol_table_resolve_types(&resolver, &root);

  SymbolTable *pkg = root.symbols[0]->scope;
  Symbol *main = symbol_lookup(pkg, "main");
  mu_check(main != NULL);

  Symbol *a = symbol_lookup(main->scope, "a");
  Symbol *b = symbol_lookup(main->scope, "b");
  mu_check(a != NULL);
  mu_check(b != NULL);
  mu_check(a->type != NULL);
  mu_check(a->type->kind == TYPE_I32);
  mu_check(b->type != NULL);
  mu_check(b->type->kind == TYPE_I32);

  resolver.resolve_expr = true;
  resolver.scope = &root;
  type_check_package(&resolver, package);
}

MU_TEST_SUITE(test_suite_symbol_table) {
  /* Variables */
  MU_RUN_TEST(test_sym_var);
  MU_RUN_TEST(test_sym_unsigned_var);
  /* Pending until unsigned types are not collapsed to signed kinds and
     declarations preserve their declared type across initialization. */
  (void)test_sym_unsigned_distinct_types;
  (void)test_sym_unsigned_initializer_keeps_declared_type;
  MU_RUN_TEST(test_sym_var_inferred_types);

  /* Structs */
  MU_RUN_TEST(test_sym_struct);
  MU_RUN_TEST(test_sym_named_struct_reference);

  /* Functions */
  MU_RUN_TEST(test_sym_func);
  MU_RUN_TEST(test_sym_func_parameters);
  MU_RUN_TEST(test_sym_func_body);

  /* Compound types */
  MU_RUN_TEST(test_sym_pointer);
  MU_RUN_TEST(test_sym_pointer_to_pointer);
  /* PENDING: array types are unimplemented end to end -- parse_type() has no
     `[N]T` case and convert_type()/resolve_type() assert on TYPE_ARRAY.
     Enable both once arrays are supported. */
  /* MU_RUN_TEST(test_sym_array); */
  /* MU_RUN_TEST(test_sym_pointer_array); */
  /* Referenced so they keep being compiled while they are disabled. */
  (void)test_sym_array;
  (void)test_sym_pointer_array;

  /* Scopes */
  MU_RUN_TEST(test_sym_scope_tree);
  MU_RUN_TEST(test_sym_type_checking);
  MU_RUN_TEST(test_undefined_call);
  MU_RUN_TEST(test_sym_while_block_scope);
  MU_RUN_TEST(test_sym_for_loop_scope);
  MU_RUN_TEST(test_sym_for_loop_shadows_outer_var);
  MU_RUN_TEST(test_sym_anonymous_blocks_do_not_collide);
  MU_RUN_TEST(test_sym_if_else_block_scopes);
  MU_RUN_TEST(test_sym_negative_numbers);

  /* End to end */
  MU_RUN_TEST(test_sym_example_file);
}
