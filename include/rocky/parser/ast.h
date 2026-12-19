#ifndef ROCKY_PARSER_AST_H
#define ROCKY_PARSER_AST_H

#include <rocky/lexer/token.h>
#include <stdbool.h>
#include <stdint.h>

/* ── Types ────────────────────────────────────────────────── */

typedef enum {
    TYPE_I8,
    TYPE_I16,
    TYPE_I32,
    TYPE_I64,
    TYPE_U8,
    TYPE_U16,
    TYPE_U32,
    TYPE_U64,
    TYPE_USIZE,
    TYPE_F32,
    TYPE_F64,
    TYPE_BOOL,
    TYPE_STRING,
    TYPE_VOID,
    TYPE_POINTER,
    TYPE_RECORD,
    TYPE_ARRAY,
    TYPE_FUNCTION,
    TYPE_ERROR
} TypeKind;

/* ── Operators ────────────────────────────────────────────── */

typedef enum {
    UNOP_NEG,
    UNOP_BITNOT,
    UNOP_LOGICNOT,
    UNOP_ADDRESS,
    UNOP_DEREF,
} UnaryOp;

typedef enum {
    BINOP_ADD,
    BINOP_SUB,
    BINOP_MUL,
    BINOP_DIV,
    BINOP_MOD,
    BINOP_BAND,
    BINOP_BOR,
    BINOP_BXOR,
    BINOP_SHL,
    BINOP_SHR,
    BINOP_EQ,
    BINOP_NEQ,
    BINOP_LT,
    BINOP_GT,
    BINOP_LE,
    BINOP_GE,
    BINOP_AND,
    BINOP_OR,
} BinaryOp;

/* ── AST node ─────────────────────────────────────────────── */

typedef struct Expr Expr;
typedef struct TypeExpr TypeExpr;
typedef struct Param Param;

typedef enum {
    EXPR_INT_LIT,
    EXPR_FLOAT_LIT,
    EXPR_BOOL_LIT,
    EXPR_STRING_LIT,

    EXPR_IDENT,
    EXPR_UNARY,
    EXPR_BINARY,
    EXPR_CAST,
    EXPR_CALL,
    EXPR_ARRAY,
    EXPR_RECORD,
    EXPR_FIELD,
    EXPR_INDEX
} ExprKind;

typedef struct ExprList ExprList;

struct ExprList {
    Expr* expr;
    ExprList* next;
};

typedef struct FieldInit {
    Token name;
    Expr* value;
    const Param* field;
    struct FieldInit* next;
} FieldInit;

struct Expr {
    ExprKind kind;
    Token token;
    const TypeExpr* type; // Set by semantic analysis.
    bool is_place;        // True when the expression refers to writable storage.

    union {
        struct {
            uint64_t magnitude;
            bool negative;
        } integer;
        double fval;
        int bval;

        const Token* binding; // Identifier declaration, stable after scope exit.

        struct {
            UnaryOp op;
            Expr* operand;
        } unary;

        struct {
            BinaryOp op;
            Expr* lhs;
            Expr* rhs;
        } binary;

        struct {
            TypeKind to;
            Expr* operand;
        } cast;

        struct {
            Expr* callee;
            ExprList* args;
        } call;

        ExprList* elements;
        FieldInit* fields;

        struct {
            Expr* base;
            Token name;
            const Param* field;
        } field;

        struct {
            Expr* base;
            Expr* index;
        } subscript;

        struct {
            const char* start;
            int len;
        } str;
    } as;
};

#endif
