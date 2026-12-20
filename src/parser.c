/**
 * @file
 * @brief Build a syntax tree from a token stream with operator precedence rules.
 * @ingroup Parser
 */

#include <errno.h>
#include <math.h>
#include <rocky/arena.h>
#include <rocky/debug.h>
#include <rocky/lexer/token.h>
#include <rocky/parser/nodes.h>
#include <rocky/parser/parser.h>
#include <rocky/parser/sema/type.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Stmt* parse_stmt(Parser* p);
static Stmt* parse_variable_declaration(Parser* p);
static Expr* parse_expr(Parser* p, int min_bp);
static _Noreturn void parse_error(Parser* p, Token t, const char* message);

/* ── Allocator ───────────────────────────────────────────── */

/** Allocates a zeroed statement node and sets its kind and source token. */
static Stmt* alloc_stmt(Parser* p, StmtKind kind, Token tok) {
    Stmt* s = arena_alloc(p->arena, sizeof(Stmt));
    memset(s, 0, sizeof(Stmt));
    s->kind = kind;
    s->token = tok;
    s->next = NULL;
    return s;
}
/** Allocates a parameter or field node with its declared name and type. */
static Param* alloc_param(Parser* p, Token name, TypeExpr* type) {
    Param* param = arena_alloc(p->arena, sizeof(Param));
    memset(param, 0, sizeof(Param));
    param->name = name;
    param->next = NULL;
    param->type = type;
    return param;
}

/** Allocates a zeroed type node with the given kind. */
static TypeExpr* alloc_type_expr(Parser* p, TypeKind kind) {
    TypeExpr* t = arena_alloc(p->arena, sizeof(TypeExpr));
    memset(t, 0, sizeof(TypeExpr));
    t->kind = kind;
    return t;
}

/** Allocates a zeroed expression node and limits the total node count. */
static Expr* alloc_expr(Parser* p, ExprKind kind, Token tok) {
    // shortcut: cap tree depth through node count until later passes use explicit stacks.
    if (++p->expression_nodes > 256)
        parse_error(p, tok, "expression is too long");
    Expr* e = arena_alloc(p->arena, sizeof(Expr));
    memset(e, 0, sizeof(Expr));
    e->kind = kind;
    e->token = tok;
    return e;
}


/** Allocates a list node for one expression. */
static ExprList* alloc_expr_list(Parser* p, Expr* expr) {
    ExprList* item = arena_alloc(
        p->arena,
        sizeof(ExprList)
    );

    memset(item, 0, sizeof(ExprList));

    item->expr = expr;
    item->next = NULL;

    return item;
}


/** Returns the token at the parser cursor without advancing it. */
static Token peek(const Parser* p) {
    return p->tokens[p->pos];
}

/** Returns the current token and advances unless it is end of input. */
static Token advance(Parser* p) {
    Token t = peek(p);
    if (t.type != TOKEN_EOF)
        p->pos++;
    return t;
}

/** Reports a parse error and transfers control to the active recovery point. */
static _Noreturn void parse_error(Parser* p, Token t, const char* message) {
    fprintf(stderr, "parse error at line %d col %d: %s (got %s)\n", t.line, t.column, message,
            token_type_str(t.type));
    p->failed = true;
    longjmp(p->on_error, 1);
}

/** Consumes one token of the required kind, or reports a parse error. */
static Token expect(Parser* p, TokenKind kind) {
    Token t = advance(p);
    if (t.type != kind) {
        char message[96];
        snprintf(message, sizeof(message), "expected %s", token_type_str(kind));
        parse_error(p, t, message);
    }
    return t;
}

/** Increments parse depth and reports an error when syntax nests too deeply. */
static void enter_rule(Parser* p) {
    // shortcut: limit recursive syntax to 128 levels, until parsing uses an explicit stack.
    if (++p->depth > 128)
        parse_error(p, peek(p), "syntax nested too deeply");
}

/* ── Binding powers ──────────────────────────────────────── */

/** Left and right binding powers for one infix operator. */
typedef struct {
    int lbp; /**< Minimum binding power for the left operand. */
    int rbp; /**< Minimum binding power for the right operand. */
} BP;

/** Returns left and right binding powers, or zero for a non-infix token. */
static BP infix_bp(TokenKind k) {
    switch (k) {
    case TOKEN_PIPEPIPE:
        return (BP){4, 5};
    case TOKEN_AMPAMP:
        return (BP){6, 7};
    case TOKEN_EQEQ:
    case TOKEN_BANGEQ:
        return (BP){8, 9};
    case TOKEN_LT:
    case TOKEN_GT:
    case TOKEN_LTEQ:
    case TOKEN_GTEQ:
        return (BP){10, 11};
    case TOKEN_PIPE:
        return (BP){12, 13};
    case TOKEN_CARET:
        return (BP){14, 15};
    case TOKEN_AMP:
        return (BP){16, 17};
    case TOKEN_LSHIFT:
    case TOKEN_RSHIFT:
        return (BP){18, 19};
    case TOKEN_PLUS:
    case TOKEN_MINUS:
        return (BP){20, 21};
    case TOKEN_STAR:
    case TOKEN_SLASH:
    case TOKEN_PERCENT:
        return (BP){22, 23};
    default:
        return (BP){0, 0};
    }
}

/** Returns unary binding power, or -1 for a non-prefix token. */
static int prefix_bp(TokenKind k) {
    switch (k) {
    case TOKEN_MINUS:
    case TOKEN_TILDE:
    case TOKEN_BANG:
    case TOKEN_AMP:
    case TOKEN_STAR:
        return 24;
    default:
        return -1;
    }
}

/* ── Operator mapping ────────────────────────────────────── */

/** Maps a supported prefix token to its unary AST operation. */
static UnaryOp tok_to_unop(TokenKind k) {
    switch (k) {
    case TOKEN_MINUS:
        return UNOP_NEG;
    case TOKEN_TILDE:
        return UNOP_BITNOT;
    case TOKEN_BANG:
        return UNOP_LOGICNOT;
    case TOKEN_AMP:
        return UNOP_ADDRESS;
    case TOKEN_STAR:
        return UNOP_DEREF;
    default:
        exit(1);
    }
}

/** Maps a supported infix token to its binary AST operation. */
static BinaryOp tok_to_binop(TokenKind k) {
    switch (k) {
    case TOKEN_PLUS:
        return BINOP_ADD;
    case TOKEN_MINUS:
        return BINOP_SUB;
    case TOKEN_STAR:
        return BINOP_MUL;
    case TOKEN_SLASH:
        return BINOP_DIV;
    case TOKEN_PERCENT:
        return BINOP_MOD;
    case TOKEN_AMP:
        return BINOP_BAND;
    case TOKEN_PIPE:
        return BINOP_BOR;
    case TOKEN_CARET:
        return BINOP_BXOR;
    case TOKEN_LSHIFT:
        return BINOP_SHL;
    case TOKEN_RSHIFT:
        return BINOP_SHR;
    case TOKEN_EQEQ:
        return BINOP_EQ;
    case TOKEN_BANGEQ:
        return BINOP_NEQ;
    case TOKEN_LT:
        return BINOP_LT;
    case TOKEN_GT:
        return BINOP_GT;
    case TOKEN_LTEQ:
        return BINOP_LE;
    case TOKEN_GTEQ:
        return BINOP_GE;
    case TOKEN_AMPAMP:
        return BINOP_AND;
    case TOKEN_PIPEPIPE:
        return BINOP_OR;
    default:
        exit(1);
    }
}

/* ── Core Pratt loop ─────────────────────────────────────── */

void parser_init(Parser* p, const Token* tokens, Arena* arena) {
    p->tokens = tokens;
    p->arena = arena;
    p->pos = 0;
    p->depth = 0;
    p->failed = false;
}

/** Reads a decimal integer magnitude and reports overflow beyond uint64_t. */
static uint64_t parse_integer(Parser* p, Token token) {
    uint64_t value = 0;
    for (size_t i = 0; i < token.length; i++) {
        unsigned digit = (unsigned)(token.start[i] - '0');
        if (value > (UINT64_MAX - digit) / 10)
            parse_error(p, token, "integer literal is out of range");
        value = value * 10 + digit;
    }
    return value;
}

/** Reads a floating-point literal and rejects invalid or out-of-range values. */
static double parse_float(Parser* p, Token token) {
    char* end;
    errno = 0;
    double value = strtod(token.start, &end);
    if (!isfinite(value) || (errno == ERANGE && value == 0.0) || end != token.start + token.length)
        parse_error(p, token, "invalid or out of range float literal");
    return value;
}

/** Parses comma-separated expressions and consumes the closing delimiter. */
static ExprList* parse_expr_list(Parser* p, TokenKind close) {
    ExprList* head = NULL;
    ExprList** next = &head;
    while (peek(p).type != close) {
        *next = alloc_expr_list(p, parse_expr(p, 0));
        next = &(*next)->next;
        if (peek(p).type != TOKEN_COMMA)
            break;
        advance(p);
    }
    expect(p, close);
    return head;
}

/** Parses named field values and consumes the closing brace. */
static FieldInit* parse_field_values(Parser* p) {
    FieldInit* head = NULL;
    FieldInit** next = &head;
    while (peek(p).type != TOKEN_RBRACE) {
        Token name = expect(p, TOKEN_IDENTIFIER);
        expect(p, TOKEN_COLON);
        FieldInit* field = arena_alloc(p->arena, sizeof(*field));
        *field = (FieldInit){.name = name, .value = parse_expr(p, 0)};
        *next = field;
        next = &field->next;
        if (peek(p).type != TOKEN_COMMA)
            break;
        advance(p);
    }
    expect(p, TOKEN_RBRACE);
    return head;
}

/** Builds a literal, name, grouped expression, or unary expression from a consumed token. */
static Expr* parse_prefix(Parser* p, Token tok) {
    Expr* lhs = NULL;

    switch (tok.type) {
    case TOKEN_INT:
        lhs = alloc_expr(p, EXPR_INT_LIT, tok);
        lhs->as.integer.magnitude = parse_integer(p, tok);
        break;
    case TOKEN_FLOAT:
        lhs = alloc_expr(p, EXPR_FLOAT_LIT, tok);
        lhs->as.fval = parse_float(p, tok);
        break;
    case TOKEN_TRUE:
    case TOKEN_FALSE: {
        lhs = alloc_expr(p, EXPR_BOOL_LIT, tok);
        lhs->as.bval = (tok.type == TOKEN_TRUE) ? 1 : 0;
        break;
    }
    case TOKEN_IDENTIFIER:
        if (peek(p).type == TOKEN_LBRACE) {
            advance(p);
            lhs = alloc_expr(p, EXPR_RECORD, tok);
            lhs->as.fields = parse_field_values(p);
        } else {
            lhs = alloc_expr(p, EXPR_IDENT, tok);
        }
        break;
    case TOKEN_LBRACKET:
        lhs = alloc_expr(p, EXPR_ARRAY, tok);
        lhs->as.elements = parse_expr_list(p, TOKEN_RBRACKET);
        break;
    case TOKEN_LPAREN: {
        lhs = parse_expr(p, 0);
        expect(p, TOKEN_RPAREN);
        break;
    }
    case TOKEN_MINUS:
    case TOKEN_TILDE:
    case TOKEN_AMP:
    case TOKEN_STAR:
    case TOKEN_BANG: {
        Expr* operand = parse_expr(p, prefix_bp(tok.type));
        if (tok.type == TOKEN_MINUS && operand->kind == EXPR_INT_LIT &&
            !operand->as.integer.negative) {
            operand->as.integer.negative = operand->as.integer.magnitude != 0;
            lhs = operand;
            break;
        }
        if (tok.type == TOKEN_MINUS && operand->kind == EXPR_FLOAT_LIT &&
            !signbit(operand->as.fval)) {
            operand->as.fval = -operand->as.fval;
            lhs = operand;
            break;
        }
        lhs = alloc_expr(p, EXPR_UNARY, tok);
        lhs->as.unary.op = tok_to_unop(tok.type);
        lhs->as.unary.operand = operand;
        break;
    }
    case TOKEN_STRING: {
        lhs = alloc_expr(p, EXPR_STRING_LIT, tok);
        lhs->as.str.start = tok.start + 1;
        lhs->as.str.len = (int)tok.length - 2;
        break;
    }
    default:
        parse_error(p, tok, "expected an expression");
    }
    return lhs;
}

/** Parses an expression with Pratt binding powers and limits recursive syntax depth. */
static Expr* parse_expr(Parser* p, int min_bp) {
    enter_rule(p);
    Expr* lhs = parse_prefix(p, advance(p));

    for (;;) {
        Token op = peek(p);
        if (op.type == TOKEN_LPAREN) {
            advance(p);
            Expr* call = alloc_expr(p, EXPR_CALL, op);
            call->as.call.callee = lhs;
            call->as.call.args = parse_expr_list(p, TOKEN_RPAREN);
            lhs = call;
            continue;
        }
        if (op.type == TOKEN_DOT) {
            advance(p);
            Expr* field = alloc_expr(p, EXPR_FIELD, op);
            field->as.field.base = lhs;
            field->as.field.name = expect(p, TOKEN_IDENTIFIER);
            lhs = field;
            continue;
        }
        if (op.type == TOKEN_LBRACKET) {
            advance(p);
            Expr* subscript = alloc_expr(p, EXPR_INDEX, op);
            subscript->as.subscript.base = lhs;
            subscript->as.subscript.index = parse_expr(p, 0);
            expect(p, TOKEN_RBRACKET);
            lhs = subscript;
            continue;
        }
        if (op.type == TOKEN_AS) {
            advance(p);
            Token target = advance(p);
            TypeKind cast_type = builtin_type_from_token(target.type);
            if (cast_type == TYPE_ERROR || cast_type == TYPE_STRING)
                parse_error(p, target, "expected a numeric or bool cast type");
            Expr* cast = alloc_expr(p, EXPR_CAST, op);
            cast->as.cast.to = cast_type;
            cast->as.cast.operand = lhs;
            lhs = cast;
            continue;
        }

        BP bp = infix_bp(op.type);

        if (bp.lbp == 0 || bp.lbp <= min_bp)
            break;

        advance(p);

        Expr* rhs = parse_expr(p, bp.rbp);
        Expr* bin = alloc_expr(p, EXPR_BINARY, op);
        bin->as.binary.op = tok_to_binop(op.type);
        bin->as.binary.lhs = lhs;
        bin->as.binary.rhs = rhs;
        lhs = bin;
    }

    p->depth--;
    return lhs;
}

/** Resets the expression node count and parses one complete value expression. */
static Expr* parse_value(Parser* p) {
    p->expression_nodes = 0;
    return parse_expr(p, 0);
}

Expr* parse_expression(Parser* p) {
    if (setjmp(p->on_error))
        return NULL;
    Expr* expr = parse_value(p);
    expect(p, TOKEN_EOF);
    return expr;
}

/** Parses a primitive, named struct, array, or pointer type. */
static TypeExpr* parse_type_expr(Parser* p) {
    enter_rule(p);
    Token token = advance(p);
    TypeExpr* type;
    if (token.type == TOKEN_LBRACKET) {
        TypeExpr* element = parse_type_expr(p);
        expect(p, TOKEN_SEMICOLON);
        Token length = expect(p, TOKEN_INT);
        uint64_t count = parse_integer(p, length);
        if (count == 0)
            parse_error(p, length, "array length must be positive");
        expect(p, TOKEN_RBRACKET);
        type = alloc_type_expr(p, TYPE_ARRAY);
        type->defi.array.element = element;
        type->defi.array.length = count;
    } else {
        TypeKind kind = builtin_type_from_token(token.type);
        if (token.type == TOKEN_IDENTIFIER)
            kind = TYPE_RECORD;
        else if (kind == TYPE_ERROR)
            parse_error(p, token, "expected a type");
        type = alloc_type_expr(p, kind);
        if (kind == TYPE_RECORD)
            type->defi.record.name = token;
    }

    unsigned pointers = 0;
    while (peek(p).type == TOKEN_STAR) {
        if (++pointers > 128)
            parse_error(p, peek(p), "pointer type nested too deeply");
        advance(p);

        TypeExpr* pointer = alloc_type_expr(
            p,
            TYPE_POINTER
        );

        pointer->defi.pointer.base = type;
        type = pointer;
    }

    p->depth--;
    return type;
}

/** Tests whether a token starts an assignment or increment operation. */
static bool is_assignment(TokenKind kind) {
    return kind == TOKEN_EQUAL || kind == TOKEN_PLUS_EQUAL || kind == TOKEN_MINUS_EQUAL ||
           kind == TOKEN_PLUS_PLUS || kind == TOKEN_MINUS_MINUS;
}

/** Parses an assignment after its target. Increment and decrement use a value of one. */
static Stmt* finish_assignment(Parser* p, Expr* target) {
    Token op = advance(p);
    if (!is_assignment(op.type))
        parse_error(p, op, "expected an assignment operator");
    Expr* value;
    if (op.type == TOKEN_PLUS_PLUS || op.type == TOKEN_MINUS_MINUS) {
        value = alloc_expr(p, EXPR_INT_LIT, op);
        value->as.integer.magnitude = 1;
    } else {
        value = parse_value(p);
    }

    Stmt* stmt = alloc_stmt(p, STMT_ASSIGN, op);
    stmt->defi.assign_stmt.target = target;
    stmt->defi.assign_stmt.op = op.type;
    stmt->defi.assign_stmt.value = value;
    return stmt;
}

/** Parses an empty, expression, or assignment statement and consumes its semicolon. */
static Stmt* parse_expr_stmt(Parser* p) {
    Token token = peek(p);
    Stmt* stmt;
    if (token.type == TOKEN_SEMICOLON) {
        stmt = alloc_stmt(p, STMT_EXPR, token);
    } else {
        Expr* expr = parse_value(p);
        if (is_assignment(peek(p).type)) {
            stmt = finish_assignment(p, expr);
        } else {
            stmt = alloc_stmt(p, STMT_EXPR, token);
            stmt->defi.expr_stmt.expr = expr;
        }
    }
    expect(p, TOKEN_SEMICOLON);
    return stmt;
}

/** Parses a braced statement list and wraps it in a block node. */
static Stmt* parse_block(Parser* p) {
    Token t = expect(p, TOKEN_LBRACE);
    Stmt* head = NULL;
    Stmt* traverse = NULL;
    while (peek(p).type != TOKEN_EOF && peek(p).type != TOKEN_RBRACE) {
        Stmt* s = parse_stmt(p);
        if (head == NULL) {
            head = s; // special case for first node
            traverse = head;
        } else {
            traverse->next = s; // all other nodes
            traverse = traverse->next;
        }
    }
    expect(p, TOKEN_RBRACE);
    Stmt* s = alloc_stmt(p, STMT_BLOCK, t);
    s->defi.block_stmt.body = head;
    return s;
}

/** Parses named and typed parameters or fields between the given delimiters. */
static Param* parse_params(Parser* p, TokenKind open, TokenKind close) {
    expect(p, open);
    Param* head = NULL;
    Param* traverse = head;
    if (peek(p).type == close) {
        advance(p);
        return NULL;
    }
    while (true) {
        Token t = expect(p, TOKEN_IDENTIFIER);
        expect(p, TOKEN_COLON);
        TypeExpr* adv = parse_type_expr(p);

        Param* param = alloc_param(p, t, adv);
        if (head == NULL) {
            head = param;
            traverse = head;
        } else {
            traverse->next = param;
            traverse = traverse->next;
        }
        Token next = peek(p);

        if (next.type == close || next.type == TOKEN_EOF) {
            break;
        }
        expect(p, TOKEN_COMMA);
        if (peek(p).type == close)
            break;
    }
    expect(p, close);
    return head;
}

/** Parses a while condition and its loop body. */
static Stmt* parse_while(Parser* p) {
    Token t = advance(p);
    expect(p, TOKEN_LPAREN);
    Expr* cond = parse_value(p);
    expect(p, TOKEN_RPAREN);
    Stmt* body = parse_stmt(p);
    Stmt* s = alloc_stmt(p, STMT_WHILE, t);
    s->defi.while_stmt.cond = cond;
    s->defi.while_stmt.body = body;
    return s;
}

/** Parses initialization, condition, update, and body for a for loop. */
static Stmt* parse_for(Parser* p) {
    Token t = advance(p);
    expect(p, TOKEN_LPAREN);
    Stmt* declaration = NULL;
    TokenKind init = peek(p).type;
    if (init == TOKEN_VAR) {
        declaration = parse_variable_declaration(p);
    } else {
        declaration = finish_assignment(p, parse_value(p));
        expect(p, TOKEN_SEMICOLON);
    }
    Expr* cond = parse_value(p);
    expect(p, TOKEN_SEMICOLON);
    Stmt* update = finish_assignment(p, parse_value(p));
    expect(p, TOKEN_RPAREN);
    Stmt* body = parse_stmt(p);
    Stmt* s = alloc_stmt(p, STMT_FOR, t);
    s->defi.for_stmt.declaration = declaration;
    s->defi.for_stmt.cond = cond;
    s->defi.for_stmt.update = update;
    s->defi.for_stmt.body = body;
    return s;
}

/** Parses a return statement with an optional value and a required semicolon. */
static Stmt* parse_return(Parser* p) {
    Token t = advance(p);
    Expr* value = peek(p).type == TOKEN_SEMICOLON ? NULL : parse_value(p);
    expect(p, TOKEN_SEMICOLON);
    Stmt* s = alloc_stmt(p, STMT_RETURN, t);
    s->defi.return_stmt.value = value;
    return s;
}

/** Parses a condition, its true branch, and an optional else branch. */
static Stmt* parse_if(Parser* p) {
    Token t = advance(p);
    expect(p, TOKEN_LPAREN);
    Expr* cond = parse_value(p);
    expect(p, TOKEN_RPAREN);
    Stmt* block = parse_stmt(p);
    Token t2 = peek(p);
    Stmt* else_body = NULL;
    if (t2.type == TOKEN_ELSE) {
        advance(p);
        else_body = parse_stmt(p);
    }
    Stmt* s = alloc_stmt(p, STMT_IF, t);
    s->defi.if_stmt.cond = cond;
    s->defi.if_stmt.body = block;
    s->defi.if_stmt.else_body = else_body;
    return s;
}

/** Parses a continue statement and consumes its semicolon. */
static Stmt* parse_continue(Parser* p) {
    Token t = advance(p);
    expect(p, TOKEN_SEMICOLON);
    Stmt* s = alloc_stmt(p, STMT_CONTINUE, t);
    return s;
}

/** Parses a break statement and consumes its semicolon. */
static Stmt* parse_break(Parser* p) {
    Token t = advance(p);
    expect(p, TOKEN_SEMICOLON);
    Stmt* s = alloc_stmt(p, STMT_BREAK, t);
    return s;
}

/** Parses a variable name, optional type, and required initializer. */
static Stmt* parse_variable_declaration(Parser* p) {
    TypeExpr* type = NULL;
    advance(p); // var
    Token name = expect(p, TOKEN_IDENTIFIER);

    if (peek(p).type == TOKEN_COLON) {
        advance(p);
        type = parse_type_expr(p);
    }

    expect(p, TOKEN_EQUAL);
    Expr* expr = parse_value(p);
    expect(p, TOKEN_SEMICOLON);

    Stmt* s = alloc_stmt(p, STMT_DECLARATION, name);
    s->defi.declaration_stmt.name = name;
    s->defi.declaration_stmt.type = type;
    s->defi.declaration_stmt.expr = expr;
    return s;
}

/** Parses a function definition or an external function prototype. */
static Stmt* parse_func(Parser* p) {
    Token t = advance(p);
    bool external = t.type == TOKEN_EXTERN;
    if (external)
        expect(p, TOKEN_FUNCTION);
    Token name = expect(p, TOKEN_IDENTIFIER);

    Param* params = parse_params(p, TOKEN_LPAREN, TOKEN_RPAREN);
    Token adv = peek(p);
    TypeExpr* return_type = NULL;
    if (adv.type == TOKEN_COLON) {
        advance(p);
        return_type = parse_type_expr(p);
    }
    Stmt* body = NULL;
    if (external)
        expect(p, TOKEN_SEMICOLON);
    else
        body = parse_block(p);
    Stmt* s = alloc_stmt(p, STMT_FUNC, t);
    s->defi.func_stmt.name = name;
    s->defi.func_stmt.params = params;
    s->defi.func_stmt.body = body;
    s->defi.func_stmt.return_type = return_type;
    return s;
}

/** Selects the statement parser from the current token. */
static Stmt* parse_stmt_kind(Parser* p) {
    Token t = peek(p);
    TypeKind kind = builtin_type_from_token(t.type);
    if (kind != TYPE_ERROR) {
        return parse_expr_stmt(p);
    }
    switch (t.type) {
    case TOKEN_LBRACE: {
        return parse_block(p);
    }
    case TOKEN_IF: {
        return parse_if(p);
    }
    case TOKEN_FOR: {
        return parse_for(p);
    }
    case TOKEN_WHILE: {
        return parse_while(p);
    }
    case TOKEN_RETURN: {
        return parse_return(p);
    }
    case TOKEN_BREAK: {
        return parse_break(p);
    }
    case TOKEN_CONTINUE: {
        return parse_continue(p);
    }
    case TOKEN_VAR:
        return parse_variable_declaration(p);
    default:
        return parse_expr_stmt(p);
    }
}

/** Parses one statement while enforcing the syntax depth limit. */
static Stmt* parse_stmt(Parser* p) {
    enter_rule(p);
    Stmt* stmt = parse_stmt_kind(p);
    p->depth--;
    return stmt;
}

/** Parses a struct declaration with named fields and a required semicolon. */
static Stmt* parse_struct(Parser* p) {
    Token token = advance(p);
    if (token.type == TOKEN_EXTERN)
        expect(p, TOKEN_STRUCT);
    Token name = expect(p, TOKEN_IDENTIFIER);
    Param* fields = parse_params(p, TOKEN_LBRACE, TOKEN_RBRACE);
    expect(p, TOKEN_SEMICOLON);
    Stmt* stmt = alloc_stmt(p, STMT_STRUCT, token);
    stmt->defi.record_stmt.external = token.type == TOKEN_EXTERN;
    stmt->defi.record_stmt.name = name;
    stmt->defi.record_stmt.fields = fields;
    return stmt;
}

/** Parses a global variable, function, or struct declaration. */
static Stmt* parse_top_level(Parser* p) {
    Token t = peek(p);
    if (t.type == TOKEN_STRUCT ||
        (t.type == TOKEN_EXTERN && p->tokens[p->pos + 1].type == TOKEN_STRUCT))
        return parse_struct(p);
    if (t.type == TOKEN_EXTERN || t.type == TOKEN_FUNCTION)
        return parse_func(p);
    if (t.type == TOKEN_VAR)
        return parse_variable_declaration(p);
    parse_error(p, t, "expected a top-level declaration");
}

Stmt* parse_program(Parser* p) {
    if (setjmp(p->on_error))
        return NULL;
    Stmt* head = NULL;
    Stmt* traverse = NULL;
    while (peek(p).type != TOKEN_EOF) {
        Stmt* s = parse_top_level(p);
        if (head == NULL) {
            head = s;
            traverse = head;
        } else {
            traverse->next = s;
            traverse = traverse->next;
        }
    }
    return head;
}
