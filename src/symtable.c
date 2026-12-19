#include <rocky/debug.h>
#include <rocky/parser/sema/symtable.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void init_sym_table(SymbolTable* table) {
    *table = (SymbolTable){0};
}

void free_sym_table(SymbolTable* table) {
    free(table->symbols);
    init_sym_table(table);
}

void begin_scope(SymbolTable* table) {
    table->current_depth++;
}

void end_scope(SymbolTable* table) {
    while (table->count && table->symbols[table->count - 1].scope_depth == table->current_depth)
        table->count--;
    table->current_depth--;
}

Symbol* resolve_symbol(SymbolTable* table, const Token* name) {
    // The last matching declaration is the innermost one.
    for (size_t i = table->count; i > 0; i--) {
        Symbol* entry = &table->symbols[i - 1];
        if (entry->name->length == name->length &&
            memcmp(entry->name->start, name->start, name->length) == 0)
            return entry;
    }
    return NULL;
}

bool declare_symbol(SymbolTable* table, const Token* name, TypeExpr* type, Stmt* function) {
    Symbol* previous = resolve_symbol(table, name);
    if (previous && previous->scope_depth == table->current_depth)
        return false;

    if (table->count == table->capacity) {
        size_t capacity = table->capacity ? table->capacity * 2 : 16;
        Symbol* entries = realloc(table->symbols, capacity * sizeof(*entries));
        if (!entries) {
            fprintf(stderr, "error: out of memory\n");
            exit(1);
        }
        table->symbols = entries;
        table->capacity = capacity;
    }
    table->symbols[table->count++] = (Symbol){name, type, function, table->current_depth};
    return true;
}

void dump_symbol_table(const SymbolTable* table) {
    printf("Symbol Table\n");
    for (size_t i = 0; i < table->count; i++) {
        const Symbol* entry = &table->symbols[i];
        const Token* name = entry->name;
        if (entry->function)
            printf("Function: %.*s\n", (int)name->length, name->start);
        else
            printf("Variable: %.*s: %s (scope: %d)\n", (int)name->length, name->start,
                   datatype_str(entry->type->kind), entry->scope_depth);
    }
}
