#ifndef ROCKY_PARSER_PARSER_H
#define ROCKY_PARSER_PARSER_H

#include <rocky/arena.h>
#include <rocky/parser/nodes.h>
#include <setjmp.h>

typedef struct Parser {
    const Token* tokens; // Ends with TOKEN_EOF.
    size_t pos;
    Arena* arena;
    unsigned depth;
    unsigned expression_nodes;
    bool failed;
    jmp_buf on_error; // Stops the current parse without terminating the compiler.
} Parser;

void parser_init(Parser* p, const Token* tokens, Arena* arena);
Expr* parse_expression(Parser* p);
Stmt* parse_program(Parser* p);

#endif
