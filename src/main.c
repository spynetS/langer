#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include "ast.h"
#include "lexer.h"
#include "parser.h"
#include "llvm.h"
#include "symbol_table.h"
#include "type_resolver.h"
#define STB_DS_IMPLEMENTATION
#include "../include/stb_ds.h"
#include "utils.h"
#include "../include/sb.h"
#define VERSION "0.0.1"


char *std_path = "/usr/share/langer/std/";
char *output_file = "a.out";
int should_delete_tmp_files = 1; // 0: no, 1: yes 
int run = 0; // 0: doesnt run, 1: runs
int no_std = 0;
int compile_only = 0;
  
void print_package(Package *package) {
  debug_log("package %s\n", package->package.value);
  for(int i = 0; i < arrlen(package->declarations); i ++) {
    print_ast(package->declarations[i], 0);
  }
}
void print_help() {
  printf("Langer (%s) is a toy systems language inspired by go, odin and c\n", VERSION);
  printf("Compile file using `langer ./main.l -o main` which outputs a `main` executable \n\n");

  printf("run         Run flag, if a executable was made it will be run\n");
  printf("-c          Compile only\n");
  printf("-L          Linker flags (ex -L -lraylib -lm)\n");
  printf("-o          Output flag, what the main exeutable should be names\n");
  printf("--no-clean  Will prevent the compiler from removing the llvm generated code\n");
  printf("--no-std    Will prevent the compiler from compiling std code\n");
  
}


void handle_args(int argc, char** argv, char*** files, char ***linker_flags) {
  if (argc == 1) {
    print_help();
    exit(0);
  }
  

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "-h") == 0) {
      print_help();
      exit(0);
    } else if (strcmp(argv[i], "-o") == 0) {
      output_file = strdup(argv[i + 1]);
      i++;
    } else if (strcmp(argv[i], "run") == 0) {
      run = 1;
    } else if (strcmp(argv[i], "-c") == 0) {
      compile_only = 1;
    } else if (strcmp(argv[i], "--no-clean") == 0) {
      should_delete_tmp_files = 0;
    } else if (strcmp(argv[i], "--no-std") == 0) {
      no_std = 1;
    } else if (strcmp(argv[i], "-L") == 0) {
      arrput(*linker_flags, argv[++i]);
    } else {
      arrput(*files, argv[i]);
    }
  }
}

int remove_backend_files(char **files) {

  StringBuilder *builder = sb_create();
  sb_appendf(builder, "rm ");
  for (int i = 0; i < arrlen(files); i++) {
    debug_log("removing temp file %s\n", files[i]);
    sb_appendf(builder, "%s ", files[i]);
  }


  int status = system(sb_concat(builder));
  if (status == -1) {
    perror("system");
    return 1;
  }

  sb_free(builder);
  return 0;
}

int compile_backend(char** files, char** linker_flags) {
  StringBuilder *builder = sb_create();
  sb_appendf(builder, "clang ");
  if (compile_only == 1)
    sb_appendf(builder, "-c ");
  for(int i = 0; i < arrlen(files); i++) {
    sb_appendf(builder, "%s ", files[i]);
  }
  for(int i = 0; i < arrlen(linker_flags); i++) {
    sb_appendf(builder, "%s ", linker_flags[i]);
  }
  sb_appendf(builder, "./std/runtime.c ", output_file);

  if (compile_only != 1)
    sb_appendf(builder, "-o %s", output_file);

  printf("running: %s\n", sb_concat(builder));
  int status = system(sb_concat(builder));

  if (status == -1) {
    perror("system");
    return 1;
  }

  sb_free(builder);

  if (status == 0 && should_delete_tmp_files == 1)
    remove_backend_files(files);
  
  return 0;
}

void append_files(const char *folder_path,
                  const char *extension,
                  char ***files) {
    DIR *dir = opendir(folder_path);
    if (!dir)
        return;

    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        char path[4096];
        snprintf(path, sizeof(path), "%s/%s",
                 folder_path, entry->d_name);

        struct stat st;
        if (stat(path, &st) != 0)
            continue;

        if (S_ISDIR(st.st_mode)) {
            append_files(path, extension, files);
        } else if (S_ISREG(st.st_mode)) {
            size_t path_len = strlen(path);
            size_t ext_len = strlen(extension);

            if (path_len >= ext_len &&
                strcmp(path + path_len - ext_len, extension) == 0) {
                arrput(*files, strdup(path));
            }
        }
    }

    closedir(dir);
}

int run_program(void) {
  char program[255];
  sprintf(program, "./%s", output_file);
  return system(program);
}

int main(int argc, char** argv) {
  
  char **files = NULL;
  char **linker_flags = NULL;
  handle_args(argc, argv, &files, &linker_flags);

  if (!no_std)
    append_files(std_path, ".l", &files);

  Package** packages = NULL;
  SymbolTable** symbol_tables = NULL;

  SymbolTable root = {0};
  root.symbols = NULL;

  TypeResolver resolver = {0};
  resolver.scope = &root;
  debug_log("### LEXER AND PARSER ###\n");
  for (int i = 0; i < arrlen(files); i++) {
    size_t size = 0;
    char *input = read_file(files[i], &size);
    debug_log("compiling %s...\n", files[i]);

    Lexer lexer = { 0, 0, files[i], 0, input, size};

    Token* token = NULL;
    lexer_tokenize(&lexer, &token);
  
    Parser p = {0};
    p.tokens = token;
    Package* package = parse_package(&p);
    print_package(package);

    SymbolTable *table = symbol_table_package(&root, package, package->package.value);
    
    arrput(packages, package);
    arrput(symbol_tables, table);

    free(input);
  }
  debug_log("===after parsing====\n");
  print_symbol_table(&root,0);

  
  //  debug_log("### TYPE RESOLVER ###\n");
  for (int i = 0; i < arrlen(files); i++) {
    Package *package = packages[i];
    debug_log("### handle omports %s###\n", package->package.value);

    // Handle imports
    for (int j = 0; j < arrlen(package->imports); j++) {
      // assert(0);
      //  I think here is searhcingfor the package
      ImportStmt stmt = package->imports[j]->value.import_stmt;
      // if we should import all in a package
        Symbol *found = symbol_lookup_path_str(symbol_tables[i], stmt.package);
        if (found != NULL) {
          //printf("%d\n", stmt.import_all);

          if (stmt.import_all) {
            //print_symbol(found, 0);

            for (int k = 0; k < arrlen(found->scope->symbols); k++) {
              Symbol *package_symbol = found->scope->symbols[k];
              symbol_add_import(symbol_tables[i], package_symbol, package_symbol->key);
            }
            //assert(0);
          }

          //assert(0);
          symbol_add_import(symbol_tables[i], found, stmt.identifier);
        } else {
          log_span(package->imports[j]->span, "error: symbol '%s' not found \n", stmt.package);
          assert(0);
        }
    }
  }
  

  
  for (int i = 0; i < arrlen(files); i++) {
    Package *package = packages[i];
    debug_log("### type resolver %s###\n", package->package.value);

    // here we don't care about the individual expressions
    resolver.resolve_expr = false;
    resolver.scope = symbol_tables[i];

    debug_log("=======START RESOLVER %s======\n", package->package.value);
    symbol_table_resolve_types(&resolver, symbol_tables[i]);    
    debug_log("====AFTER RESOLVED====\n");
    print_symbol_table(&root, 0);
    debug_log("==========\n");
  }

  

  for (int i = 0; i < arrlen(files); i++) {
    Package *package = packages[i];
    debug_log("### resolve expressions %s###\n", package->package.value);

    // for individual varaibles we want to check expressions? IDK why directly
    resolver.resolve_expr = true;
    for(size_t i = 0; i < arrlen(root.symbols); i ++) {
      if(strcmp(root.symbols[i]->key, package->package.value) == 0)
        resolver.scope = root.symbols[i]->scope;
    }
    resolver.scope = &root;
    // now we want to check all types
    debug_log("====Start RESOLVED package '%s'====\n", package->package.value);
    type_check_package(&resolver, package);
    debug_log("==========\n");

    print_package(package);
  }

  char **irl_files = NULL;
  
  debug_log("### LLVM GENERATIONS ###\n");
  for (int i = 0; i < arrlen(files); i++) {
    Package *package = packages[i];
    
    char *file_name = gen_package(package, symbol_tables[i]);
    arrput(irl_files, file_name);
  }
  
  int status = compile_backend(irl_files, linker_flags);
  if (status == 0 && run == 1) {
    run_program();
  }

  return status;
}
