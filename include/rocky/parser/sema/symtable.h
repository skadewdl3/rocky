#ifndef ROCKY_SYMTABLE_H
#define ROCKY_SYMTABLE_H

#include <rocky/parser/nodes.h>

/** One name and its declaration while its scope is active. */
typedef struct {
    const Token* name; /**< Token that spells the declared name. */
    TypeExpr* type;    /**< Type assigned to the name. */
    Stmt* function;    /**< Function declaration, or NULL for values. */
    int scope_depth;   /**< Scope depth where the name was declared. */
} Symbol;

/**
 * @brief Stack of active declarations used for name lookup.
 *
 * Entries stay in declaration order. Ending a scope removes its declarations,
 * so lookup can find the nearest active declaration when names shadow.
 */
typedef struct {
    Symbol* symbols;      /**< Active declarations in declaration order. */
    size_t count;          /**< Number of active declarations. */
    size_t capacity;       /**< Allocated number of symbol slots. */
    int current_depth;     /**< Current lexical scope depth. */
} SymbolTable;

/** @brief Initializes an empty symbol table. */
void init_sym_table(SymbolTable* table);

/** @brief Releases storage owned by the symbol table. */
void free_sym_table(SymbolTable* table);

/** @brief Starts a nested lexical scope. */
void begin_scope(SymbolTable* table);

/** @brief Removes declarations in the current scope and returns to its parent. */
void end_scope(SymbolTable* table);

/**
 * @brief Adds a declaration to the current scope.
 * @return true when the name is available; false for a duplicate in this scope.
 */
bool declare_symbol(SymbolTable* table, const Token* name, TypeExpr* type, Stmt* function);

/** @brief Finds the nearest active declaration with this name, or NULL. */
Symbol* resolve_symbol(SymbolTable* table, const Token* name);

/** @brief Prints active declarations for compiler debugging. */
void dump_symbol_table(const SymbolTable* table);

#endif
