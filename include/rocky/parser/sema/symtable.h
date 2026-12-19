#ifndef ROCKY_SYMTABLE_H
#define ROCKY_SYMTABLE_H

#include <rocky/adt/hashmap.h>
#include <rocky/parser/nodes.h>

typedef struct Symbol Symbol;
typedef struct SymbolScope SymbolScope;

struct Symbol {
    const Token* name;
    TypeExpr* type;
    Stmt* function; // NULL for variables and parameters.
    int scope_depth;
    Symbol* next_in_scope;
};

typedef struct {
    SymbolScope* current;
} SymbolTable;

void init_sym_table(SymbolTable* table);
void free_sym_table(SymbolTable* table);
void begin_scope(SymbolTable* table);
void end_scope(SymbolTable* table);
bool declare_symbol(SymbolTable* table, const Token* name, TypeExpr* type, Stmt* function);
Symbol* resolve_symbol(SymbolTable* table, const Token* name);
void dump_symbol_table(const SymbolTable* table);

#endif
