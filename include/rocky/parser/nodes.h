#ifndef NODES_H
#define NODES_H
#include <rocky/lexer/token.h>
#include <rocky/parser/ast.h>

typedef struct Parser Parser;

typedef struct Param Param;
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
            const Token* binding;
            Expr* value;
        } assign_stmt;
    } defi;
} Stmt;

struct TypeExpr {
    TypeKind kind;

    struct {
        struct {
            TypeExpr* base;
        } pointer;
    } defi;
};

#endif
