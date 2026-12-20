/**
 * @file
 * @brief Manage a stack of scopes with one hash map per scope.
 * @ingroup Parser
 */

#include <rocky/debug.h>
#include <rocky/parser/sema/symtable.h>
#include <stdio.h>
#include <stdlib.h>

/** One lexical scope. Lookup proceeds from this scope to its parent. */
struct SymbolScope {
    HashMap* symbols;      /**< Map from name bytes to declarations in this scope. */
    Symbol* owned_symbols; /**< List of symbols to free when the scope ends. */
    SymbolScope* parent;   /**< Enclosing scope, or NULL at the root. */
    int depth;             /**< Number of enclosing scopes. */
};

/** Allocates a scope linked to its enclosing scope. */
static SymbolScope* create_scope(SymbolScope* parent) {
    SymbolScope* scope = calloc(1, sizeof(*scope));
    if (!scope) {
        fprintf(stderr, "error: out of memory\n");
        exit(1);
    }
    scope->symbols = create_hashmap(16);
    if (!scope->symbols) {
        free(scope);
        fprintf(stderr, "error: out of memory\n");
        exit(1);
    }
    scope->parent = parent;
    scope->depth = parent ? parent->depth + 1 : 0;
    return scope;
}

/** Frees a scope, its symbols, and its map. */
static void free_scope(SymbolScope* scope) {
    Symbol* symbol = scope->owned_symbols;
    while (symbol) {
        Symbol* next = symbol->next_in_scope;
        free(symbol);
        symbol = next;
    }
    free_hashmap(scope->symbols);
    free(scope);
}

void init_sym_table(SymbolTable* table) {
    table->current = create_scope(NULL);
}

void free_sym_table(SymbolTable* table) {
    while (table->current) {
        SymbolScope* parent = table->current->parent;
        free_scope(table->current);
        table->current = parent;
    }
}

void begin_scope(SymbolTable* table) {
    table->current = create_scope(table->current);
}

void end_scope(SymbolTable* table) {
    if (!table->current || !table->current->parent)
        return;
    SymbolScope* parent = table->current->parent;
    free_scope(table->current);
    table->current = parent;
}

Symbol* resolve_symbol(SymbolTable* table, const Token* name) {
    HashMapKey key = {name->start, name->length};
    for (SymbolScope* scope = table->current; scope; scope = scope->parent) {
        Symbol* symbol = hashmap_get_key(scope->symbols, key);
        if (symbol)
            return symbol;
    }
    return NULL;
}

bool declare_symbol(SymbolTable* table, const Token* name, TypeExpr* type, Stmt* function) {
    HashMapKey key = {name->start, name->length};
    if (hashmap_contains_key(table->current->symbols, key))
        return false;

    Symbol* symbol = malloc(sizeof(*symbol));
    if (!symbol) {
        fprintf(stderr, "error: out of memory\n");
        exit(1);
    }
    *symbol = (Symbol){.name = name,
                       .type = type,
                       .function = function,
                       .scope_depth = table->current->depth,
                       .next_in_scope = table->current->owned_symbols};
    if (!hashmap_set_key(table->current->symbols, key, symbol)) {
        free(symbol);
        fprintf(stderr, "error: out of memory\n");
        exit(1);
    }
    table->current->owned_symbols = symbol;
    return true;
}

void dump_symbol_table(const SymbolTable* table) {
    printf("Symbol Table\n");
    for (SymbolScope* scope = table->current; scope; scope = scope->parent) {
        for (const Symbol* symbol = scope->owned_symbols; symbol; symbol = symbol->next_in_scope) {
            const Token* name = symbol->name;
            if (symbol->function)
                printf("Function: %.*s\n", (int)name->length, name->start);
            else
                printf("Variable: %.*s: %s (scope: %d)\n", (int)name->length, name->start,
                       datatype_str(symbol->type->kind), symbol->scope_depth);
        }
    }
}
