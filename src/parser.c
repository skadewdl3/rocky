#include <errno.h>
#include <rocky/arena.h>
#include <rocky/debug.h>
#include <rocky/lexer/token.h>
#include <rocky/parser/nodes.h>
#include <rocky/parser/parser.h>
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

static Stmt* alloc_stmt(Parser* p, StmtKind kind, Token tok) {
    Stmt* s = arena_alloc(p->arena, sizeof(Stmt));
    memset(s, 0, sizeof(Stmt));
    s->kind = kind;
    s->token = tok;
    s->next = NULL;
    return s;
}
static Param* alloc_param(Parser* p, Token name, TypeExpr* type) {
    Param* param = arena_alloc(p->arena, sizeof(Param));
    memset(param, 0, sizeof(Param));
    param->name = name;
    param->next = NULL;
    param->type = type;
    return param;
}

static TypeExpr* alloc_type_expr(Parser* p, TypeKind kind) {
    TypeExpr* t = arena_alloc(p->arena, sizeof(TypeExpr));
    memset(t, 0, sizeof(TypeExpr));
    t->kind = kind;
    return t;
}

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


static Token peek(const Parser* p) {
    return p->tokens[p->pos];
}

static Token advance(Parser* p) {
    Token t = peek(p);
    if (t.type != TOKEN_EOF)
        p->pos++;
    return t;
}

static _Noreturn void parse_error(Parser* p, Token t, const char* message) {
    fprintf(stderr, "parse error at line %d col %d: %s (got %s)\n", t.line, t.column, message,
            token_type_str(t.type));
    p->failed = true;
    longjmp(p->on_error, 1);
}

static Token expect(Parser* p, TokenKind kind) {
    Token t = advance(p);
    if (t.type != kind) {
        char message[96];
        snprintf(message, sizeof(message), "expected %s", token_type_str(kind));
        parse_error(p, t, message);
    }
    return t;
}

static void enter_rule(Parser* p) {
    // shortcut: limit recursive syntax to 128 levels, until parsing uses an explicit stack.
    if (++p->depth > 128)
        parse_error(p, peek(p), "syntax nested too deeply");
}

/* ── Binding powers ──────────────────────────────────────── */

typedef struct {
    int lbp;
    int rbp;
} BP;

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

static int prefix_bp(TokenKind k) {
    switch (k) {
    case TOKEN_MINUS:
    case TOKEN_TILDE:
    case TOKEN_BANG:
        return 24;
    default:
        return -1;
    }
}

/* ── Operator mapping ────────────────────────────────────── */

static UnaryOp tok_to_unop(TokenKind k) {
    switch (k) {
    case TOKEN_MINUS:
        return UNOP_NEG;
    case TOKEN_TILDE:
        return UNOP_BITNOT;
    case TOKEN_BANG:
        return UNOP_LOGICNOT;
    default:
        exit(1);
    }
}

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

static uint64_t parse_integer(Parser* p, Token token, uint64_t limit) {
    uint64_t value = 0;
    for (size_t i = 0; i < token.length; i++) {
        unsigned digit = (unsigned)(token.start[i] - '0');
        if (value > (limit - digit) / 10)
            parse_error(p, token, "integer literal is out of range");
        value = value * 10 + digit;
    }
    return value;
}

static double parse_float(Parser* p, Token token) {
    char* end;
    errno = 0;
    double value = strtod(token.start, &end);
    if (errno == ERANGE || end != token.start + token.length)
        parse_error(p, token, "invalid or out of range float literal");
    return value;
}

static ExprList* parse_call_arguments(Parser* p) {
    expect(p, TOKEN_LPAREN);

    ExprList* head = NULL;
    ExprList* tail = NULL;

    if (peek(p).type != TOKEN_RPAREN) {
        for (;;) {
            Expr* argument = parse_expr(p, 0);
            ExprList* item = alloc_expr_list(p, argument);

            if (head == NULL) {
                head = item;
            } else {
                tail->next = item;
            }

            tail = item;

            if (peek(p).type != TOKEN_COMMA)
                break;

            advance(p);
        }
    }

    expect(p, TOKEN_RPAREN);
    return head;
}

static Expr* parse_expr(Parser* p, int min_bp) {
    enter_rule(p);
    Token tok = advance(p);
    Expr* lhs = NULL;

    switch (tok.type) {
    case TOKEN_INT: {
        lhs = alloc_expr(p, EXPR_INT_LIT, tok);
        lhs->as.ival = (int64_t)parse_integer(p, tok, INT64_MAX);
        break;
    }
    case TOKEN_FLOAT: {
        lhs = alloc_expr(p, EXPR_FLOAT_LIT, tok);
        lhs->as.fval = parse_float(p, tok);
        break;
    }
    case TOKEN_TRUE:
    case TOKEN_FALSE: {
        lhs = alloc_expr(p, EXPR_BOOL_LIT, tok);
        lhs->as.bval = (tok.type == TOKEN_TRUE) ? 1 : 0;
        break;
    }
    case TOKEN_IDENTIFIER: {
        lhs = alloc_expr(p, EXPR_IDENT, tok);
        break;
    }
    case TOKEN_LPAREN: {
        lhs = parse_expr(p, 0);
        expect(p, TOKEN_RPAREN);
        break;
    }
    case TOKEN_TYPE_INT:
    case TOKEN_TYPE_FLOAT:
    case TOKEN_TYPE_SIZE_T:
    case TOKEN_TYPE_BOOL: {
        expect(p, TOKEN_LPAREN);
        lhs = alloc_expr(p, EXPR_CAST, tok);
        lhs->as.cast.to = tok.type == TOKEN_TYPE_INT      ? TYPE_INT
                          : tok.type == TOKEN_TYPE_FLOAT  ? TYPE_FLOAT
                          : tok.type == TOKEN_TYPE_SIZE_T ? TYPE_SIZE_T
                                                          : TYPE_BOOL;
        lhs->as.cast.operand = parse_expr(p, 0);
        expect(p, TOKEN_RPAREN);
        break;
    }
    case TOKEN_MINUS:
    case TOKEN_TILDE:
    case TOKEN_BANG: {
        if (tok.type == TOKEN_MINUS && peek(p).type == TOKEN_INT) {
            uint64_t limit = (uint64_t)INT64_MAX + 1;
            if (parse_integer(p, peek(p), limit) == limit) {
                advance(p);
                lhs = alloc_expr(p, EXPR_INT_LIT, tok);
                lhs->as.ival = INT64_MIN;
                break;
            }
        }
        int bp = prefix_bp(tok.type);
        Expr* operand = parse_expr(p, bp);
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

    for (;;) {
        // Calls bind more tightly than binary operators.
        if (peek(p).type == TOKEN_LPAREN) {
            Token call_token = peek(p);
            ExprList* args = parse_call_arguments(p);

            Expr* call = alloc_expr(
                p,
                EXPR_CALL,
                call_token
            );

            call->as.call.callee = lhs;
            call->as.call.args = args;

            lhs = call;
            continue;
        }

        Token op = peek(p);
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

static TypeExpr* parse_type_expr(Parser* p) {
    Token t = peek(p);

    TypeKind kind;

    switch (t.type) {
        case TOKEN_TYPE_INT:
            kind = TYPE_INT;
            break;

        case TOKEN_TYPE_FLOAT:
            kind = TYPE_FLOAT;
            break;

        case TOKEN_TYPE_BOOL:
            kind = TYPE_BOOL;
            break;

        case TOKEN_TYPE_STRING:
            kind = TYPE_STRING;
            break;

        case TOKEN_TYPE_SIZE_T:
            kind = TYPE_SIZE_T;
            break;

        default:
            parse_error(p, t, "expected a type");
        }

    advance(p);

    TypeExpr* type = alloc_type_expr(p, kind);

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

    return type;
}

static bool is_assignment(TokenKind kind) {
    return kind == TOKEN_EQUAL || kind == TOKEN_PLUS_EQUAL || kind == TOKEN_MINUS_EQUAL ||
           kind == TOKEN_PLUS_PLUS || kind == TOKEN_MINUS_MINUS;
}

static Stmt* parse_assignment(Parser* p) {
    Token name = expect(p, TOKEN_IDENTIFIER);
    Token op = advance(p);
    if (!is_assignment(op.type))
        parse_error(p, op, "expected an assignment operator");
    Expr* value;
    p->expression_nodes = 0;
    if (op.type == TOKEN_PLUS_PLUS || op.type == TOKEN_MINUS_MINUS) {
        value = alloc_expr(p, EXPR_INT_LIT, op);
        value->as.ival = 1;
    } else {
        value = parse_value(p);
    }

    // These operators assign to a simple name, so the target has no side effects.
    if (op.type != TOKEN_EQUAL) {
        Expr* operand = alloc_expr(p, EXPR_IDENT, name);
        Expr* binary = alloc_expr(p, EXPR_BINARY, op);
        binary->as.binary.op =
            op.type == TOKEN_PLUS_EQUAL || op.type == TOKEN_PLUS_PLUS ? BINOP_ADD : BINOP_SUB;
        binary->as.binary.lhs = operand;
        binary->as.binary.rhs = value;
        value = binary;
    }

    Stmt* s = alloc_stmt(p, STMT_ASSIGN, name);
    s->defi.assign_stmt.name = name;
    s->defi.assign_stmt.value = value;
    return s;
}

static Stmt* parse_expr_stmt(Parser* p) {
    Token t = peek(p);

    // Empty Statement
    if (t.type == TOKEN_SEMICOLON) {
        advance(p);
        Stmt* s = alloc_stmt(p, STMT_EXPR, t);
        s->defi.expr_stmt.expr = NULL;
        return s;
    }

    if (t.type == TOKEN_IDENTIFIER && is_assignment(p->tokens[p->pos + 1].type)) {
        Stmt* assignment = parse_assignment(p);
        expect(p, TOKEN_SEMICOLON);
        return assignment;
    }

    // plain expression statement — function calls etc
    Expr* expr = parse_value(p);
    expect(p, TOKEN_SEMICOLON);

    Stmt* s = alloc_stmt(p, STMT_EXPR, t);
    s->defi.expr_stmt.expr = expr;
    return s;
}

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

static Param* parse_params(Parser* p) {
    expect(p, TOKEN_LPAREN);
    Param* head = NULL;
    Param* traverse = head;
    if (peek(p).type == TOKEN_RPAREN) {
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

        if (next.type == TOKEN_RPAREN || next.type == TOKEN_EOF) {
            break;
        }
        expect(p, TOKEN_COMMA);
    }
    expect(p, TOKEN_RPAREN);
    return head;
}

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

static Stmt* parse_for(Parser* p) {
    Token t = advance(p);
    expect(p, TOKEN_LPAREN);
    Stmt* declaration = NULL;
    if (peek(p).type != TOKEN_IDENTIFIER) {
        declaration = parse_variable_declaration(p);
    } else {
        declaration = parse_assignment(p);
        expect(p, TOKEN_SEMICOLON);
    }
    Expr* cond = parse_value(p);
    expect(p, TOKEN_SEMICOLON);
    Stmt* update = parse_assignment(p);
    expect(p, TOKEN_RPAREN);
    Stmt* body = parse_stmt(p);
    Stmt* s = alloc_stmt(p, STMT_FOR, t);
    s->defi.for_stmt.declaration = declaration;
    s->defi.for_stmt.cond = cond;
    s->defi.for_stmt.update = update;
    s->defi.for_stmt.body = body;
    return s;
}

static Stmt* parse_return(Parser* p) {
    Token t = advance(p);
    Expr* value = peek(p).type == TOKEN_SEMICOLON ? NULL : parse_value(p);
    expect(p, TOKEN_SEMICOLON);
    Stmt* s = alloc_stmt(p, STMT_RETURN, t);
    s->defi.return_stmt.value = value;
    return s;
}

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

static Stmt* parse_continue(Parser* p) {
    Token t = advance(p);
    expect(p, TOKEN_SEMICOLON);
    Stmt* s = alloc_stmt(p, STMT_CONTINUE, t);
    return s;
}

static Stmt* parse_break(Parser* p) {
    Token t = advance(p);
    expect(p, TOKEN_SEMICOLON);
    Stmt* s = alloc_stmt(p, STMT_BREAK, t);
    return s;
}

static Stmt* parse_variable_declaration(Parser* p) {
    TypeExpr* type = NULL;
    Token name;

    if (peek(p).type == TOKEN_VAR) {
        advance(p);
        name = expect(p, TOKEN_IDENTIFIER);

        if (peek(p).type == TOKEN_COLON) {
            advance(p);
            type = parse_type_expr(p);
        }

    } else {
        type = parse_type_expr(p);
        name = expect(p, TOKEN_IDENTIFIER);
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

static Stmt* parse_func(Parser* p) {
    Token t = advance(p);
    bool external = t.type == TOKEN_EXTERN;
    if (external)
        expect(p, TOKEN_FUNCTION);
    Token name = expect(p, TOKEN_IDENTIFIER);

    Param* params = parse_params(p);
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

static Stmt* parse_stmt_kind(Parser* p) {
    Token t = peek(p);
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
    case TOKEN_TYPE_INT:
    case TOKEN_TYPE_BOOL:
    case TOKEN_TYPE_SIZE_T:
    case TOKEN_TYPE_FLOAT:
        if (p->tokens[p->pos + 1].type == TOKEN_LPAREN)
            return parse_expr_stmt(p);
        return parse_variable_declaration(p);
    case TOKEN_TYPE_STRING:
    case TOKEN_VAR:
        return parse_variable_declaration(p);
    default:
        return parse_expr_stmt(p);
    }
}

static Stmt* parse_stmt(Parser* p) {
    enter_rule(p);
    Stmt* stmt = parse_stmt_kind(p);
    p->depth--;
    return stmt;
}

static Stmt* parse_top_level(Parser* p) {
    Token t = peek(p);
    switch (t.type) {
    case TOKEN_EXTERN:
    case TOKEN_FUNCTION: {
        return parse_func(p);
    }
    case TOKEN_TYPE_INT:
    case TOKEN_TYPE_BOOL:
    case TOKEN_TYPE_STRING:
    case TOKEN_TYPE_SIZE_T:
    case TOKEN_TYPE_FLOAT:
    case TOKEN_VAR:
        return parse_variable_declaration(p);
    default:
        parse_error(p, t, "expected a top-level declaration");
    }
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
