/**
 * @file
 * @brief Declarations and name lookup in nested scopes.
 * @ingroup Parser
 */

#ifndef ROCKY_SYMTABLE_H
#define ROCKY_SYMTABLE_H

#include <rocky/adt/hashmap.h>
#include <rocky/parser/nodes.h>

/** A declaration in the symbol table. */
typedef struct Symbol Symbol;
/** Opaque scope that owns a set of declarations. */
typedef struct SymbolScope SymbolScope;

/** One name and its declaration while its scope is active. */
struct Symbol {
    const Token* name;       /**< Token that spells the declared name. */
    TypeExpr* type;          /**< Type assigned to the name. */
    Stmt* function;          /**< Function declaration, or NULL for values. */
    int scope_depth;         /**< Scope depth where the name was declared. */
    Symbol* next_in_scope;   /**< Next declaration owned by this scope. */
};

/** Stack of active lexical scopes used for name lookup. */
typedef struct {
    SymbolScope* current; /**< Innermost active scope, or NULL after cleanup. */
} SymbolTable;

/** @brief Initializes an empty symbol table with a root scope. */
void init_sym_table(SymbolTable* table);

/** @brief Releases all scopes and symbol storage owned by the table. */
void free_sym_table(SymbolTable* table);

/** @brief Starts a nested lexical scope. */
void begin_scope(SymbolTable* table);

/** @brief Removes the current scope and returns to its parent. */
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
