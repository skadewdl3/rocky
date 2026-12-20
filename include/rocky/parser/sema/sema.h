/**
 * @file
 * @brief Name resolution, semantic checks, and diagnostics.
 * @ingroup Parser
 */

#ifndef ROCKY_SEMA_H
#define ROCKY_SEMA_H

#include <rocky/arena.h>
#include <rocky/parser/sema/symtable.h>
#include <rocky/parser/sema/type.h>

/**
 * @brief State for one semantic-analysis run.
 *
 * The checker uses this state to resolve names, track scopes and loop nesting,
 * and report errors. The syntax tree and type nodes use the supplied arena.
 */
typedef struct {
    SymbolTable table;        /**< Symbols visible during the current scope. */
    Arena* arena;              /**< Storage for type and syntax nodes. */
    Stmt* program;             /**< Program being checked. */
    int errors;                /**< Number of errors reported so far. */
    int loop_depth;            /**< Nesting depth used to check break/continue. */
    TypeExpr* current_return_type; /**< Required result type inside a function. */
} Sema;

/** @brief Initializes semantic-analysis state for the given arena. */
void init_sema(Sema* sema, Arena* arena);

/** @brief Releases semantic-analysis state owned by @p sema. */
void free_sema(Sema* sema);

/**
 * @brief Resolves names and checks a parsed program.
 * @param sema Initialized checker state.
 * @param program First statement in the program.
 * @return true when no semantic errors were found.
 *
 * This pass annotates expressions with types and resolved declarations. It
 * also reports invalid programs through @ref sema_error and the error count.
 */
bool sema_check(Sema* sema, Stmt* program);

/** @brief Finds a struct declaration by name in the checked program. */
Stmt* find_record(const Sema* sema, const Token* name);

/** @brief Compares two identifier tokens by their source spelling. */
bool same_name(const Token* left, const Token* right);

/**
 * @brief Reports a semantic error at a source token.
 * @param sema Checker state whose error count is incremented.
 * @param token Token that identifies the error location.
 * @param format printf-style diagnostic format string.
 * @param ... Values for the format string.
 */
void sema_error(Sema* sema, const Token* token, const char* format, ...);

#endif
