/** @file nodes.h
 * @brief Declarations for parsed Rocky types, parameters, and statements.
 * @ingroup Parser
 */

#ifndef NODES_H
#define NODES_H
#include <rocky/lexer/token.h>
#include <rocky/parser/ast.h>

/** Parser state used to build syntax nodes. */
typedef struct Parser Parser;

/** One statement in a program or block. */
typedef struct Stmt Stmt;

/** Function parameter or named field in a struct declaration. */
typedef struct Param {
    Token name;       /**< Name written in the declaration. */
    TypeExpr* type;   /**< Declared type. */
    Param* next;      /**< Next parameter or field, or NULL. */
} Param;

/** @brief Statement forms represented in the syntax tree. */
typedef enum {
    STMT_EXPR,        /**< Expression used as a statement. */
    STMT_IF,          /**< Conditional with optional `else` block. */
    STMT_WHILE,       /**< `while` loop. */
    STMT_RETURN,      /**< Return from the current function. */
    STMT_FOR,         /**< Three-part `for` loop. */
    STMT_BLOCK,       /**< Braced sequence of statements. */
    STMT_FUNC,        /**< Function declaration. */
    STMT_STRUCT,      /**< Struct declaration, including external structs. */
    STMT_DECLARATION, /**< Variable declaration. */
    STMT_ASSIGN,      /**< Assignment to a place expression. */
    STMT_CONTINUE,    /**< Continue with the next loop iteration. */
    STMT_BREAK        /**< Exit the current loop. */
} StmtKind;

/**
 * @brief One parsed statement and its child nodes.
 *
 * @p next links statements in source order. The active @p defi member depends
 * on @p kind. Semantic analysis resolves names and checks types after parsing.
 */
typedef struct Stmt {
    StmtKind kind;       /**< Which statement form is stored below. */
    Token token;         /**< Source token used for diagnostics. */
    struct Stmt* next;   /**< Next statement in this list, or NULL. */
    /** Child nodes for the statement form selected by @p kind. */
    union {
        struct {
            TypeExpr* type; /**< Optional declared type, or NULL for inference. */
            Token name;     /**< Variable name. */
            Expr* expr;     /**< Initial value required by a declaration. */
        } declaration_stmt; /**< Variable declaration and initializer. */

        struct {
            Expr* expr; /**< Expression to evaluate. */
        } expr_stmt; /**< Expression statement or empty statement. */
        struct {
            Expr* cond;      /**< Condition expression. */
            Stmt* body;      /**< Statement executed when true. */
            Stmt* else_body; /**< Optional statement executed when false. */
        } if_stmt; /**< Conditional branches. */
        struct {
            Expr* cond; /**< Condition checked before each iteration. */
            Stmt* body; /**< Loop body. */
        } while_stmt; /**< Loop with a test before each iteration. */
        struct {
            Stmt* declaration; /**< Initialization statement. */
            Expr* cond;         /**< Loop condition. */
            Stmt* update;       /**< Update statement after each iteration. */
            Stmt* body;         /**< Loop body. */
        } for_stmt; /**< Loop with initialization, test, and update. */
        struct {
            Expr* value; /**< Returned expression, or NULL for `return;`. */
        } return_stmt; /**< Function exit with an optional value. */
        struct {
            Stmt* body; /**< First statement in the block. */
        } block_stmt; /**< Statements in a local scope. */
        struct {
            Token name;           /**< Function name. */
            Param* params;        /**< Parameters in source order. */
            Stmt* body;           /**< Function body, or NULL for a prototype. */
            TypeExpr* return_type;/**< Declared result type. */
        } func_stmt; /**< Function definition or external prototype. */
        struct {
            Token name;           /**< Struct name. */
            Param* fields;        /**< Fields in declaration order. */
            bool external;        /**< True when layout is provided by foreign code. */
            bool layout_checked;  /**< True after the checker validates its layout. */
        } record_stmt; /**< Struct declaration and layout state. */
        struct {
            Expr* target; /**< Place expression that receives the assigned value. */
            TokenKind op; /**< Assignment operator, including compound forms. */
            Expr* value;  /**< Expression assigned to the target. */
        } assign_stmt; /**< Assignment or update of a writable expression. */
    } defi;
} Stmt;

/**
 * @brief Type syntax used by declarations and type checking.
 *
 * Primitive types use only @p kind. Pointer, record, and array types also use
 * the matching member of @p defi. Arrays store their length in the type, so
 * their storage size is fixed and they remain distinct from pointers.
 */
struct TypeExpr {
    TypeKind kind; /**< Primitive kind or aggregate type category. */

    /** Type details for pointer, struct, and array types. */
    union {
        struct {
            TypeExpr* base; /**< Type pointed to. */
        } pointer; /**< Type of the object at the pointer address. */
        struct {
            Token name;        /**< Struct name. */
            Stmt* declaration;/**< Struct declaration that defines the type. */
        } record; /**< Named struct and its declaration. */
        struct {
            TypeExpr* element; /**< Type of each array element. */
            uint64_t length;   /**< Number of elements in the fixed-size array. */
        } array; /**< Fixed array dimensions for one level of nesting. */
    } defi;
};

#endif
