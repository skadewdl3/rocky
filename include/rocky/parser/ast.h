#ifndef ROCKY_PARSER_AST_H
#define ROCKY_PARSER_AST_H

#include <rocky/lexer/token.h>
#include <stdbool.h>
#include <stdint.h>

/** @defgroup Parser Parsing and semantic analysis
 * @brief Turn source tokens into checked syntax trees.
 */

/** @file ast.h
 * @brief Type and expression nodes shared by the parser and semantic checker.
 * @ingroup Parser
 *
 * The parser records source structure in these nodes. Semantic analysis then
 * fills in resolved types and bindings. This separation lets students inspect
 * syntax before they study type checking.
 */

/** @brief Kinds of values and types in Rocky. */
typedef enum {
    TYPE_I8,      /**< Signed 8-bit integer. */
    TYPE_I16,     /**< Signed 16-bit integer. */
    TYPE_I32,     /**< Signed 32-bit integer. */
    TYPE_I64,     /**< Signed 64-bit integer. */
    TYPE_U8,      /**< Unsigned 8-bit integer. */
    TYPE_U16,     /**< Unsigned 16-bit integer. */
    TYPE_U32,     /**< Unsigned 32-bit integer. */
    TYPE_U64,     /**< Unsigned 64-bit integer. */
    TYPE_USIZE,   /**< Unsigned integer used for sizes and array indexes. */
    TYPE_F32,     /**< 32-bit floating-point number. */
    TYPE_F64,     /**< 64-bit floating-point number. */
    TYPE_BOOL,    /**< Boolean value: true or false. */
    TYPE_STRING,  /**< String value. */
    TYPE_VOID,    /**< No value, used for function results. */
    TYPE_POINTER, /**< Address of a value. */
    TYPE_RECORD,  /**< User-defined struct type. */
    TYPE_ARRAY,   /**< Fixed-length array; it does not decay to a pointer. */
    TYPE_FUNCTION,/**< Function type. */
    TYPE_ERROR    /**< Error marker used to continue checking after a failure. */
} TypeKind;

/** @brief Unary operations stored in the syntax tree. */
typedef enum {
    UNOP_NEG,     /**< Numeric negation: `-value`. */
    UNOP_BITNOT,  /**< Bitwise complement: `~value`. */
    UNOP_LOGICNOT,/**< Boolean negation: `!value`. */
    UNOP_ADDRESS, /**< Address of a place: `&value`. */
    UNOP_DEREF,   /**< Value at a pointer: `*pointer`. */
} UnaryOp;

/** @brief Binary operations stored in the syntax tree. */
typedef enum {
    BINOP_ADD,  /**< Addition: `left + right`. */
    BINOP_SUB,  /**< Subtraction: `left - right`. */
    BINOP_MUL,  /**< Multiplication: `left * right`. */
    BINOP_DIV,  /**< Division: `left / right`. */
    BINOP_MOD,  /**< Remainder: `left % right`. */
    BINOP_BAND, /**< Bitwise AND: `left & right`. */
    BINOP_BOR,  /**< Bitwise OR: `left | right`. */
    BINOP_BXOR, /**< Bitwise XOR: `left ^ right`. */
    BINOP_SHL,  /**< Left shift: `left << right`. */
    BINOP_SHR,  /**< Right shift: `left >> right`. */
    BINOP_EQ,   /**< Equality comparison: `left == right`. */
    BINOP_NEQ,  /**< Inequality comparison: `left != right`. */
    BINOP_LT,   /**< Less-than comparison. */
    BINOP_GT,   /**< Greater-than comparison. */
    BINOP_LE,   /**< Less-than-or-equal comparison. */
    BINOP_GE,   /**< Greater-than-or-equal comparison. */
    BINOP_AND,  /**< Short-circuit boolean AND: `left && right`. */
    BINOP_OR,   /**< Short-circuit boolean OR: `left || right`. */
} BinaryOp;

/** Expression in the parsed program. */
typedef struct Expr Expr;
/** Type syntax, later linked to a declared type where needed. */
typedef struct TypeExpr TypeExpr;
/** Function parameter or struct field declaration. */
typedef struct Param Param;

/** @brief Expression forms that the parser can build. */
typedef enum {
    EXPR_INT_LIT,   /**< Integer literal, kept unsigned until its type is known. */
    EXPR_FLOAT_LIT, /**< Floating-point literal. */
    EXPR_BOOL_LIT,  /**< `true` or `false`. */
    EXPR_STRING_LIT,/**< String literal. */

    EXPR_IDENT,  /**< Name that semantic analysis resolves to a declaration. */
    EXPR_UNARY,  /**< One-operand operation, including address and dereference. */
    EXPR_BINARY, /**< Two-operand operation. */
    EXPR_CAST,   /**< Explicit or implicit cast. */
    EXPR_CALL,   /**< Function call. */
    EXPR_ARRAY,  /**< Fixed-size array literal. */
    EXPR_RECORD, /**< Struct literal. */
    EXPR_FIELD,  /**< Struct field access with `.`. */
    EXPR_INDEX   /**< Array indexing with `[]`. */
} ExprKind;

/** Linked list of expressions, used for arguments and array elements. */
typedef struct ExprList ExprList;

/** One expression and the next expression in a list. */
struct ExprList {
    Expr* expr;      /**< Current expression. */
    ExprList* next;  /**< Next list node, or NULL at the end. */
};

/** One named field value in a struct literal. */
typedef struct FieldInit {
    Token name;              /**< Field name from source text. */
    Expr* value;              /**< Expression assigned to this field. */
    const Param* field;       /**< Resolved field declaration, set by sema. */
    struct FieldInit* next;  /**< Next field value, or NULL. */
} FieldInit;

/**
 * @brief Parsed expression plus information added by semantic analysis.
 *
 * The @p token points to the source construct. Semantic analysis sets @p type
 * and @p is_place. A place names writable storage, such as a variable or an
 * array element. This distinction lets the checker reject `&1` and assignment
 * to a temporary value.
 */
struct Expr {
    ExprKind kind;         /**< Which union member describes this expression. */
    Token token;           /**< Source token used for diagnostics. */
    const TypeExpr* type;  /**< Inferred or checked type; set by sema. */
    bool is_place;         /**< True when this expression refers to writable storage. */

    /** Data for the expression form selected by @p kind. */
    union {
        struct {
            uint64_t magnitude; /**< Absolute value before contextual typing. */
            bool negative;      /**< True when source has a leading minus. */
        } integer; /**< Sign and magnitude of an integer literal. */
        double fval;            /**< Floating-point value. */
        int bval;               /**< Boolean value, stored as zero or one. */

        const Token* binding;   /**< Resolved declaration for an identifier. */

        struct {
            UnaryOp op;         /**< Operation to apply. */
            Expr* operand;      /**< The single input expression. */
        } unary; /**< Prefix operator and its operand. */

        struct {
            BinaryOp op;        /**< Operation to apply. */
            Expr* lhs;          /**< Left input expression. */
            Expr* rhs;          /**< Right input expression. */
        } binary; /**< Infix operator and its two operands. */

        struct {
            TypeKind to;        /**< Destination type of the conversion. */
            Expr* operand;      /**< Value being converted. */
        } cast; /**< Explicit or implicit type conversion. */

        struct {
            Expr* callee;       /**< Expression that names the function. */
            ExprList* args;     /**< Call arguments in source order. */
        } call; /**< Function and argument list. */

        ExprList* elements;     /**< Array elements in source order. */
        FieldInit* fields;      /**< Values in a struct literal. */

        struct {
            Expr* base;         /**< Struct expression being accessed. */
            Token name;         /**< Field name from source. */
            const Param* field; /**< Resolved field declaration, set by sema. */
        } field; /**< Field access on a struct value. */

        struct {
            Expr* base;         /**< Array or pointer expression. */
            Expr* index;        /**< Index expression, required to have type usize. */
        } subscript; /**< Array access by index. */

        struct {
            const char* start;  /**< First byte of the string contents. */
            int len;            /**< Number of bytes in the string contents. */
        } str; /**< Source bytes inside the string quotes. */
    } as;
};

#endif
