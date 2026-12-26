#include "minunit.h"
#include "../src/lexer.h"
#include <string.h>
#include <stdio.h>
#include "../include/stb_ds.h"




MU_TEST(test_a) {
  Lexer lexer = {0};
  lexer.bytes = "asd asd_ asd1 asd_1";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_IDENTIFER);
  mu_check(tokens[1].kind == TOKEN_IDENTIFER);
  mu_check(tokens[2].kind == TOKEN_IDENTIFER);
  mu_check(tokens[3].kind == TOKEN_IDENTIFER);
}


MU_TEST(test_string_literal) {
  Lexer lexer = {0};
  lexer.bytes = "\"asd123_asd3123!\"";
  lexer.bytes_length = strlen(lexer.bytes);
  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(arrlen(tokens) > 0);
  mu_check(tokens[0].kind == TOKEN_STRING_LITERAL);
}


MU_TEST(test_wrong_string_literal) {

  Lexer lexer = {0};
  lexer.bytes = "\"asd123_asd3123!";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(arrlen(tokens) == 1);
}


MU_TEST(test_keywords)
{
    Lexer lexer = {0};
    lexer.bytes = "if else while return func struct i32 f64 true false";
    lexer.bytes_length = strlen(lexer.bytes);

    Token *tokens = NULL;
    lexer_tokenize(&lexer, &tokens);
    
    mu_check(arrlen(tokens) == 11);

    mu_check(tokens[0].kind == TOKEN_IF);
    mu_check(tokens[1].kind == TOKEN_ELSE);
    mu_check(tokens[2].kind == TOKEN_WHILE);
    mu_check(tokens[3].kind == TOKEN_RETURN);
    mu_check(tokens[4].kind == TOKEN_FUNC);
    mu_check(tokens[5].kind == TOKEN_STRUCT);
    mu_check(tokens[6].kind == TOKEN_I32);
    mu_check(tokens[7].kind == TOKEN_F64);
    mu_check(tokens[8].kind == TOKEN_TRUE);
    mu_check(tokens[9].kind == TOKEN_FALSE);

    arrfree(tokens);
}


MU_TEST(test_numbers) {

  Lexer lexer = {0};
  lexer.bytes = "100 0 1 1.0 0.1";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_INTEGER_LITERAL);
  mu_check(tokens[1].kind == TOKEN_INTEGER_LITERAL);
  mu_check(tokens[2].kind == TOKEN_INTEGER_LITERAL);
  mu_check(tokens[3].kind == TOKEN_FLOAT_LITERAL);
  mu_check(tokens[4].kind == TOKEN_FLOAT_LITERAL);
}

MU_TEST(test_chars) {

  Lexer lexer = {0};
  lexer.bytes = "'a' '1' '!' ' ' '\n'";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_CHAR_LITERAL);
  mu_check(tokens[1].kind == TOKEN_CHAR_LITERAL);
  mu_check(tokens[2].kind == TOKEN_CHAR_LITERAL);
  mu_check(tokens[3].kind == TOKEN_CHAR_LITERAL);
  mu_check(tokens[4].kind == TOKEN_CHAR_LITERAL);
}

MU_TEST(test_operators) {

  Lexer lexer = {0};
  lexer.bytes = "+ - * / & || = == % < > <= >= !=";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_PLUS);
  mu_check(tokens[1].kind == TOKEN_MINUS);
  mu_check(tokens[2].kind == TOKEN_STAR);
  mu_check(tokens[3].kind == TOKEN_SLASH);
  mu_check(tokens[4].kind == TOKEN_AMPER);
  mu_check(tokens[5].kind == TOKEN_OR);
  mu_check(tokens[6].kind == TOKEN_ASSIGN);
  mu_check(tokens[7].kind == TOKEN_EQUAL);
  mu_check(tokens[8].kind == TOKEN_MOD);
  mu_check(tokens[9].kind == TOKEN_LESS);
  mu_check(tokens[10].kind == TOKEN_GREATER);
  mu_check(tokens[11].kind == TOKEN_LE);
  mu_check(tokens[12].kind == TOKEN_GE);
  mu_check(tokens[13].kind == TOKEN_NOTEQUAL);
}

/* The operator assigners are folded into one token by lex_two(), which is
   what lets parse_assignment() tell `a += 1` from `a + (= 1)`. */
MU_TEST(test_compound_assign_operators) {

  Lexer lexer = {0};
  lexer.bytes = "+= -= *= /=";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_PLUS_ASSIGN);
  mu_check(tokens[1].kind == TOKEN_MINUS_ASSIGN);
  mu_check(tokens[2].kind == TOKEN_MULT_ASSIGN);
  mu_check(tokens[3].kind == TOKEN_DIVIDE_ASSIGN);
  mu_check(tokens[4].kind == TOKEN_EOF);

  /* no space is needed around them */
  lexer = (Lexer){0};
  lexer.bytes = "i+=1";
  lexer.bytes_length = strlen(lexer.bytes);
  tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_IDENTIFER);
  mu_check(tokens[1].kind == TOKEN_PLUS_ASSIGN);
  mu_check(tokens[2].kind == TOKEN_INTEGER_LITERAL);

  /* a space splits them back into two tokens */
  lexer = (Lexer){0};
  lexer.bytes = "i + = 1";
  lexer.bytes_length = strlen(lexer.bytes);
  tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[1].kind == TOKEN_PLUS);
  mu_check(tokens[2].kind == TOKEN_ASSIGN);
}

MU_TEST(test_comments) {

  Lexer lexer = {0};
  lexer.bytes = "// asdjh !a kjhowa int bla 123123 / asdw\n /* adlkalskjd */";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(arrlen(tokens) == 1); // because of EOF
}


MU_TEST(test_types) {

  Lexer lexer = {0};
  lexer.bytes = "char byte i16 int i32 i64 float f32 f64 double void bool";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_BYTE);
  mu_check(tokens[1].kind == TOKEN_BYTE);
  mu_check(tokens[2].kind == TOKEN_I16);
  mu_check(tokens[3].kind == TOKEN_I32);
  mu_check(tokens[4].kind == TOKEN_I32);
  mu_check(tokens[5].kind == TOKEN_I64);
  mu_check(tokens[6].kind == TOKEN_F32);
  mu_check(tokens[7].kind == TOKEN_F32);
  mu_check(tokens[8].kind == TOKEN_F64);
  mu_check(tokens[9].kind == TOKEN_F64);
  mu_check(tokens[10].kind == TOKEN_VOID);
  mu_check(tokens[11].kind == TOKEN_BOOL);
}


MU_TEST(test_unsigned_types) {

  Lexer lexer = {0};
  lexer.bytes = "u8 u16 u32 u64";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_U8);
  mu_check(tokens[1].kind == TOKEN_U16);
  mu_check(tokens[2].kind == TOKEN_U32);
  mu_check(tokens[3].kind == TOKEN_U64);

  /* unsigned type names are only keywords when they are the whole word */
  lexer = (Lexer){0};
  lexer.bytes = "u8x u16_t";
  lexer.bytes_length = strlen(lexer.bytes);
  tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_IDENTIFER);
  mu_check(tokens[1].kind == TOKEN_IDENTIFER);
  mu_check(tokens[2].kind == TOKEN_EOF);
}


MU_TEST(test_person_program) {

  Lexer lexer = {0};
  lexer.bytes =
    "package main;\n"
    "\n"
    "import std.fmt.println;\n"
    "import std.mem.*;\n"
    "\n"
    "public struct Person {\n"
    "\tpublic age: int;\n"
    "\tprivate name: string;\n"
    "}\n"
    "\n"
    "public func new(): *Person {\n"
    "\tperson : *Person = malloc(sizeof(Person));\n"
    "\tperson.age = 22;\n"
    "\tperson.name = \"Alfred\";\n"
    "\treturn person;\n"
    "}\n"
    "\n"
    "func main(): int {\n"
    "\t// this is init\n"
    "\talfred := new();\n"
    "\t//printing\n"
    "\tprintln(\"Hello World!, Im {}\", alfred.name);\n"
    "\t/* Then we change the body of it */\n"
    "\talfred* = (Person){67, \"billy\"}\n"
    "\tprintln(\"Hello World!, Im {}\", alfred.name);\n"
    "\n"
    "\treturn 0;\n"
    "}\n";

  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);

  int i = 0;

  /* package main; */
  mu_check(tokens[i++].kind == TOKEN_PACKAGE);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* import std.fmt.println; */
  mu_check(tokens[i++].kind == TOKEN_IMPORT);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);   // std
  mu_check(tokens[i++].kind == TOKEN_DOT);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);   // fmt
  mu_check(tokens[i++].kind == TOKEN_DOT);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);   // println
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* import std.mem.*; */
  mu_check(tokens[i++].kind == TOKEN_IMPORT);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);   // std
  mu_check(tokens[i++].kind == TOKEN_DOT);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);   // mem
  mu_check(tokens[i++].kind == TOKEN_DOT);
  mu_check(tokens[i++].kind == TOKEN_STAR);
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* public struct Person { */
  mu_check(tokens[i++].kind == TOKEN_PUBLIC);
  mu_check(tokens[i++].kind == TOKEN_STRUCT);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_LCBRACK);

  /* public age: int; */
  mu_check(tokens[i++].kind == TOKEN_PUBLIC);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_COLON);
  mu_check(tokens[i++].kind == TOKEN_I32);
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* private name: string; */
  mu_check(tokens[i++].kind == TOKEN_PRIVATE);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_COLON);
  mu_check(tokens[i++].kind == TOKEN_STRING);  // string
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* } */
  mu_check(tokens[i++].kind == TOKEN_RCBRACK);

  /* public func new(): *Person { */
  mu_check(tokens[i++].kind == TOKEN_PUBLIC);
  mu_check(tokens[i++].kind == TOKEN_FUNC);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);  // new
  mu_check(tokens[i++].kind == TOKEN_LPAR);
  mu_check(tokens[i++].kind == TOKEN_RPAR);
  mu_check(tokens[i++].kind == TOKEN_COLON);
  mu_check(tokens[i++].kind == TOKEN_STAR);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);  // Person
  mu_check(tokens[i++].kind == TOKEN_LCBRACK);

  /* person : *Person = malloc(sizeof(Person)); */
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);  // person
  mu_check(tokens[i++].kind == TOKEN_COLON);
  mu_check(tokens[i++].kind == TOKEN_STAR);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);  // Person
  mu_check(tokens[i++].kind == TOKEN_ASSIGN);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);  // malloc
  mu_check(tokens[i++].kind == TOKEN_LPAR);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);  // sizeof
  mu_check(tokens[i++].kind == TOKEN_LPAR);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);  // Person
  mu_check(tokens[i++].kind == TOKEN_RPAR);
  mu_check(tokens[i++].kind == TOKEN_RPAR);
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* person.age = 22; */
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_DOT);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_ASSIGN);
  mu_check(tokens[i++].kind == TOKEN_INTEGER_LITERAL);
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* person.name = "Alfred"; */
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_DOT);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_ASSIGN);
  mu_check(tokens[i++].kind == TOKEN_STRING_LITERAL);
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* return person; */
  mu_check(tokens[i++].kind == TOKEN_RETURN);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* } */
  mu_check(tokens[i++].kind == TOKEN_RCBRACK);

  /* func main(): int { */
  mu_check(tokens[i++].kind == TOKEN_FUNC);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_LPAR);
  mu_check(tokens[i++].kind == TOKEN_RPAR);
  mu_check(tokens[i++].kind == TOKEN_COLON);
  mu_check(tokens[i++].kind == TOKEN_I32);
  mu_check(tokens[i++].kind == TOKEN_LCBRACK);

  /* alfred := new(); */
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_COLON);
  mu_check(tokens[i++].kind == TOKEN_ASSIGN);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_LPAR);
  mu_check(tokens[i++].kind == TOKEN_RPAR);
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* println("Hello World!, Im {}", alfred.name); */
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_LPAR);
  mu_check(tokens[i++].kind == TOKEN_STRING_LITERAL);
  mu_check(tokens[i++].kind == TOKEN_COMMA);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_DOT);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_RPAR);
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* alfred* = (Person){67, "billy"} */
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_STAR);
  mu_check(tokens[i++].kind == TOKEN_ASSIGN);
  mu_check(tokens[i++].kind == TOKEN_LPAR);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_RPAR);
  mu_check(tokens[i++].kind == TOKEN_LCBRACK);
  mu_check(tokens[i++].kind == TOKEN_INTEGER_LITERAL);
  mu_check(tokens[i++].kind == TOKEN_COMMA);
  mu_check(tokens[i++].kind == TOKEN_STRING_LITERAL);
  mu_check(tokens[i++].kind == TOKEN_RCBRACK);

  /* println("Hello World!, Im {}", alfred.name); */
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_LPAR);
  mu_check(tokens[i++].kind == TOKEN_STRING_LITERAL);
  mu_check(tokens[i++].kind == TOKEN_COMMA);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_DOT);
  mu_check(tokens[i++].kind == TOKEN_IDENTIFER);
  mu_check(tokens[i++].kind == TOKEN_RPAR);
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* return 0; */
  mu_check(tokens[i++].kind == TOKEN_RETURN);
  mu_check(tokens[i++].kind == TOKEN_INTEGER_LITERAL);
  mu_check(tokens[i++].kind == TOKEN_SEMICOLON);

  /* } */
  mu_check(tokens[i++].kind == TOKEN_RCBRACK);

  /* EOF */
  //mu_check(tokens[i].kind == TOKEN_EOF);
}

MU_TEST(test_visibility) {
  Lexer lexer = {0};
  lexer.bytes = "private public";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_PRIVATE);
  mu_check(tokens[1].kind == TOKEN_PUBLIC);
}

MU_TEST(test_remaining_keywords) {
  Lexer lexer = {0};
  lexer.bytes = "package import extern enum union for";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_PACKAGE);
  mu_check(tokens[1].kind == TOKEN_IMPORT);
  mu_check(tokens[2].kind == TOKEN_EXTERN);
  mu_check(tokens[3].kind == TOKEN_ENUM);
  mu_check(tokens[4].kind == TOKEN_UNION);
  mu_check(tokens[5].kind == TOKEN_FOR);
}

MU_TEST(test_delimiters) {
  Lexer lexer = {0};
  lexer.bytes = "( ) { } [ ] , . ; :";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_LPAR);
  mu_check(tokens[1].kind == TOKEN_RPAR);
  mu_check(tokens[2].kind == TOKEN_LCBRACK);
  mu_check(tokens[3].kind == TOKEN_RCBRACK);
  mu_check(tokens[4].kind == TOKEN_LBRACK);
  mu_check(tokens[5].kind == TOKEN_RBRACK);
  mu_check(tokens[6].kind == TOKEN_COMMA);
  mu_check(tokens[7].kind == TOKEN_DOT);
  mu_check(tokens[8].kind == TOKEN_SEMICOLON);
  mu_check(tokens[9].kind == TOKEN_COLON);
}

/* `&&` is deliberately *not* folded into a single TOKEN_AND by the lexer
   (see the commented-out lex_two in lex()). parse_and() reconstructs the
   operator from two adjacent TOKEN_AMPERs, so it depends on this. */
MU_TEST(test_logical_and_is_two_ampers) {
  Lexer lexer = {0};
  lexer.bytes = "a && b";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].kind == TOKEN_IDENTIFER);
  mu_check(tokens[1].kind == TOKEN_AMPER);
  mu_check(tokens[2].kind == TOKEN_AMPER);
  mu_check(tokens[3].kind == TOKEN_IDENTIFER);
}

MU_TEST(test_eof_is_last_token) {
  Lexer lexer = {0};
  lexer.bytes = "a";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(arrlen(tokens) == 2);
  mu_check(tokens[0].kind == TOKEN_IDENTIFER);
  mu_check(tokens[arrlen(tokens) - 1].kind == TOKEN_EOF);
}

MU_TEST(test_empty_input) {
  Lexer lexer = {0};
  lexer.bytes = "";
  lexer.bytes_length = 0;

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(arrlen(tokens) == 1);
  mu_check(tokens[0].kind == TOKEN_EOF);
}

MU_TEST(test_spans) {
  Lexer lexer = {0};
  lexer.bytes = "ab\ncd";
  lexer.bytes_length = strlen(lexer.bytes);

  Token *tokens = NULL;
  lexer_tokenize(&lexer, &tokens);
  mu_check(tokens[0].span.start.line == 1);
  mu_check(tokens[1].span.start.line == 2);
}



MU_TEST_SUITE(test_suite_lexer) {
	MU_RUN_TEST(test_a);
	MU_RUN_TEST(test_string_literal);
  MU_RUN_TEST(test_wrong_string_literal);
  MU_RUN_TEST(test_keywords);
  MU_RUN_TEST(test_numbers);
  MU_RUN_TEST(test_chars);
  MU_RUN_TEST(test_operators);
  MU_RUN_TEST(test_compound_assign_operators);
  MU_RUN_TEST(test_comments);
  MU_RUN_TEST(test_types);
  MU_RUN_TEST(test_unsigned_types);
  MU_RUN_TEST(test_person_program);

  MU_RUN_TEST(test_visibility);
  MU_RUN_TEST(test_remaining_keywords);
  MU_RUN_TEST(test_delimiters);
  MU_RUN_TEST(test_logical_and_is_two_ampers);
  MU_RUN_TEST(test_eof_is_last_token);
  MU_RUN_TEST(test_empty_input);
  MU_RUN_TEST(test_spans);
}
