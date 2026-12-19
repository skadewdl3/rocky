#ifndef NODES_H
#define NODES_H
#include <rocky/lexer/token.h>
#include <rocky/parser/ast.h>

typedef struct Parser Parser;

typedef struct Stmt Stmt;

typedef struct Param {
    Token name;
    TypeExpr* type;
    Param* next;
} Param;

typedef enum {
    STMT_EXPR,
    STMT_IF,
    STMT_WHILE,
    STMT_RETURN,
    STMT_FOR,
    STMT_BLOCK,
    STMT_FUNC,
    STMT_STRUCT,
    STMT_DECLARATION,
    STMT_ASSIGN,
    STMT_CONTINUE,
    STMT_BREAK
} StmtKind;

typedef struct Stmt {
    StmtKind kind;
    Token token;
    struct Stmt* next;
    union {
        struct {
            TypeExpr* type;
            Token name;
            Expr* expr;
        } declaration_stmt;

        struct {
            Expr* expr;
        } expr_stmt;
        struct {
            Expr* cond;
            Stmt* body;
            Stmt* else_body;
        } if_stmt;
        struct {
            Expr* cond;
            Stmt* body;
        } while_stmt;
        struct {
            Stmt* declaration;
            Expr* cond;
            Stmt* update;
            Stmt* body;
        } for_stmt;
        struct {
            Expr* value;
        } return_stmt;
        struct {
            Stmt* body;
        } block_stmt;
        struct {
            Token name;
            Param* params;
            Stmt* body;
            TypeExpr* return_type;
        } func_stmt;
        struct {
            Token name;
            Param* fields;
            bool external;
            bool layout_checked;
        } record_stmt;
        struct {
            Expr* target;
            TokenKind op;
            Expr* value;
        } assign_stmt;
    } defi;
} Stmt;

struct TypeExpr {
    TypeKind kind;

    union {
        struct {
            TypeExpr* base;
        } pointer;
        struct {
            Token name;
            Stmt* declaration;
        } record;
        struct {
            TypeExpr* element;
            uint64_t length;
        } array;
    } defi;
};

#endif
