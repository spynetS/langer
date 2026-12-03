#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "type.h"
#include "ast.h"
#include "type_resolver.h"
#include <stdio.h>
#include <stdbool.h>


typedef enum {
    SYMBOL_FUNCTION,
    SYMBOL_VARIABLE,
    SYMBOL_PACKAGE,
    SYMBOL_BLOCK,
    SYMBOL_TYPE,
    SYMBOL_PARAMETER,
    SYMBOL_FIELD,
    SYMBOL_IMPORT,
} SymbolKind;

typedef struct symbol_table SymbolTable;

typedef struct symbol Symbol;

typedef struct import_symbol {
  const char *alias;
  Symbol *symbol;
} ImportSymbol;

typedef struct symbol {
  SymbolKind kind;
  const char *key;
  Type *type;
  Ast *node;
  Visibility visibility;
  SymbolTable *scope;
  struct import_symbol import;// used if the symbol is a import
} Symbol;


// can be seen as the scope
typedef struct symbol_table {
  struct symbol_table *parent;
  Symbol **symbols; // stb dynamic array
  Symbol **imports; // Imported symbols
  Symbol *owner;
  
} SymbolTable; 


struct type_resolver;

Symbol *symbol_define(SymbolTable *table, Symbol *sym);
Symbol *symbol_lookup(SymbolTable *table, const char *key);
Symbol *symbol_lookup_path(SymbolTable *table, MemberAccessExpr memexpr);
Symbol *symbol_lookup_path_str(SymbolTable *table, const char *name);
Symbol *symbol_lookup_package(SymbolTable *table, const char *key, SymbolTable *scope);

Symbol *symbol_add_import(SymbolTable *table, Symbol *sym, const char *key);

SymbolTable *symbol_table_block(SymbolTable *root, BlockStmt *blockstmt);
SymbolTable *symbol_table_package(SymbolTable *root, Package *package, const char* name);

void symbol_table_resolve_types(struct type_resolver *resolver, SymbolTable *table);

void print_symbol(Symbol *sym, int depth);
void print_symbol_table(SymbolTable *scope, int depth);
  
#endif
