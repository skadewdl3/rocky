#ifndef ROCKY_SEMA_H
#define ROCKY_SEMA_H

#include <rocky/arena.h>
#include <rocky/parser/sema/symtable.h>
#include <rocky/parser/sema/type.h>

typedef struct {
    SymbolTable table;
    Arena* arena;
    Stmt* program;
    int errors;
    int loop_depth;
    TypeExpr* current_return_type;
} Sema;

void init_sema(Sema* sema, Arena* arena);
void free_sema(Sema* sema);
bool sema_check(Sema* sema, Stmt* program);
Stmt* find_record(const Sema* sema, const Token* name);
bool same_name(const Token* left, const Token* right);
void sema_error(Sema* sema, const Token* token, const char* format, ...);

#endif
