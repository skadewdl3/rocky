/**
 * @file debug.c
 * @brief Diagnostic formatting and AST pretty-printers.
 * @ingroup Debug
 */

#include <inttypes.h>
#include <rocky/debug.h>
#include <stdio.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static int use_color(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE)
        return 0;
    DWORD dwMode = 0;
    if (!GetConsoleMode(hOut, &dwMode))
        return 0;
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    return SetConsoleMode(hOut, dwMode);
}
#else
#include <unistd.h>
static int use_color(void) {
    return isatty(fileno(stdout));
}
#endif

/** @copydoc token_type_str */
const char* token_type_str(TokenKind type) {
    switch (type) {
    /*  Literals  */
    case TOKEN_INT:
        return "INT";
    case TOKEN_FLOAT:
        return "FLOAT";
    case TOKEN_STRING:
        return "STRING";

    /*  Identifiers  */
    case TOKEN_TYPE_INT:
        return "int";
    case TOKEN_TYPE_FLOAT:
        return "float";
    case TOKEN_TYPE_STRING:
        return "string";
    case TOKEN_TYPE_BOOL:
        return "bool";
    case TOKEN_TYPE_SIZE_T:
        return "size_t";
    case TOKEN_VAR:
        return "VAR";
    case TOKEN_EXTERN:
        return "EXTERN";
    case TOKEN_BREAK:
        return "BREAK";
    case TOKEN_CONTINUE:
        return "CONTINUE";
    case TOKEN_TRUE:
        return "TRUE";
    case TOKEN_FALSE:
        return "FALSE";
    case TOKEN_CARET:
        return "CARET";
    case TOKEN_BANG:
        return "BANG";
    case TOKEN_ERROR:
        return "ERROR";
    case TOKEN_IDENTIFIER:
        return "IDENTIFIER";

    /*  Keywords */
    case TOKEN_IF:
        return "IF";
    case TOKEN_ELSE:
        return "ELSE";
    case TOKEN_FOR:
        return "FOR";
    case TOKEN_WHILE:
        return "WHILE";
    case TOKEN_RETURN:
        return "RETURN";
    case TOKEN_FUNCTION:
        return "FN";

    /*  Operators  */
    case TOKEN_PLUS:
        return "PLUS";
    case TOKEN_MINUS:
        return "MINUS";
    case TOKEN_STAR:
        return "STAR";
    case TOKEN_SLASH:
        return "SLASH";
    case TOKEN_PERCENT:
        return "PERCENT";
    case TOKEN_EQUAL:
        return "EQUALS";
    case TOKEN_EQEQ:
        return "EQEQ";
    case TOKEN_BANGEQ:
        return "BANGEQ";
    case TOKEN_LT:
        return "LT";
    case TOKEN_GT:
        return "GT";
    case TOKEN_LTEQ:
        return "LTEQ";
    case TOKEN_GTEQ:
        return "GTEQ";
    case TOKEN_AMP:
        return "AMP";
    case TOKEN_PIPE:
        return "PIPE";
    case TOKEN_AMPAMP:
        return "AND";
    case TOKEN_PIPEPIPE:
        return "OR";
    case TOKEN_LSHIFT:
        return "LSHIFT";
    case TOKEN_RSHIFT:
        return "RSHIFT";
    case TOKEN_TILDE:
        return "TILDE";
    case TOKEN_PLUS_PLUS:
        return "PLUS_PLUS";
    case TOKEN_MINUS_MINUS:
        return "MINUS_MINUS";
    case TOKEN_PLUS_EQUAL:
        return "PLUS_EQUAL";
    case TOKEN_MINUS_EQUAL:
        return "MINUS_EQUAL";

    /*  Parentheses / Braces / Punctuation */
    case TOKEN_LPAREN:
        return "(";
    case TOKEN_RPAREN:
        return ")";
    case TOKEN_LBRACE:
        return "{";
    case TOKEN_RBRACE:
        return "}";
    case TOKEN_COMMA:
        return ",";
    case TOKEN_COLON:
        return ":";
    case TOKEN_SEMICOLON:
        return ";";

    /*  Special  */
    case TOKEN_EOF:
        return "EOF";
    case TOKEN_INVALID:
        return "INVALID";
    default:
        return "UNKNOWN";
    }
}

/** @copydoc print_token */
void print_token(Token* token, TokenPrintFlags flags) {
    // Null guard
    if (!token) {
        printf("[NULL TOKEN]\n");
        return;
    }

    int color = use_color();

    const char* cyan = color ? "\x1b[34m" : "";
    const char* green = color ? "\x1b[32m" : "";
    const char* yellow = color ? "\x1b[33m" : "";
    const char* red = color ? "\x1b[35m" : "";
    const char* reset = color ? "\x1b[0m" : "";

    if (flags & TOK_PRINT_FLAG_KIND)
        printf("%s%-15s%s   ", cyan, token_type_str(token->type), reset);

    if (flags & TOK_PRINT_FLAG_LEXEME) {
        if (token->start) {
            printf("%s%-15.*s%s   ", green, (int)token->length, token->start, reset);
        } else {
            printf("%s%-15s%s   ", green, "NULL", reset);
        }
    }

    if (flags & TOK_PRINT_FLAG_LINE)
        printf("%s%-5d%s   ", yellow, token->line, reset);

    if (flags & TOK_PRINT_FLAG_COL)
        printf("%s%-5d%s   ", red, token->column, reset);

    printf("\n");
}

/** @copydoc unary_op_str */
const char* unary_op_str(UnaryOp op) {
    switch (op) {
    case UNOP_NEG:
        return "-";
    case UNOP_BITNOT:
        return "~";
    case UNOP_LOGICNOT:
        return "!";
    default:
        return "?";
    }
}

/** @copydoc datatype_str */
const char* datatype_str(TypeKind t) {
    switch (t) {
    case TYPE_INT:
        return "int";
    case TYPE_FLOAT:
        return "float";
    case TYPE_BOOL:
        return "bool";
    case TYPE_STRING:
        return "string";
    case TYPE_SIZE_T:
        return "size_t";
    case TYPE_VOID:
        return "void";
    case TYPE_POINTER:
        return "pointer";
    case TYPE_ERROR:
        return "<error>";
    default:
        return "?";
    }
}

/** @copydoc binary_op_str */
const char* binary_op_str(BinaryOp op) {
    switch (op) {

    /* arithmetic */
    case BINOP_ADD:
        return "+";
    case BINOP_SUB:
        return "-";
    case BINOP_MUL:
        return "*";
    case BINOP_DIV:
        return "/";
    case BINOP_MOD:
        return "%";

    /* bitwise */
    case BINOP_BAND:
        return "&";
    case BINOP_BOR:
        return "|";
    case BINOP_BXOR:
        return "^";
    case BINOP_SHL:
        return "<<";
    case BINOP_SHR:
        return ">>";

    /* comparison */
    case BINOP_EQ:
        return "==";
    case BINOP_NEQ:
        return "!=";
    case BINOP_LT:
        return "<";
    case BINOP_GT:
        return ">";
    case BINOP_LE:
        return "<=";
    case BINOP_GE:
        return ">=";

    /* logical */
    case BINOP_AND:
        return "&&";
    case BINOP_OR:
        return "||";

    default:
        return "?";
    }
}

/** @copydoc stmt_kind_str */
const char* stmt_kind_str(StmtKind kind) {
    switch (kind) {
    case STMT_EXPR:
        return "expression";
    case STMT_IF:
        return "if";
    case STMT_WHILE:
        return "while";
    case STMT_RETURN:
        return "return";
    case STMT_FOR:
        return "for";
    case STMT_BLOCK:
        return "block";
    case STMT_FUNC:
        return "function";
    case STMT_DECLARATION:
        return "declaration";
    case STMT_ASSIGN:
        return "assignment";
    case STMT_CONTINUE:
        return "continue";
    case STMT_BREAK:
        return "break";
    default:
        return "invalid statement";
    }
}

typedef struct TreeBranch {
    const struct TreeBranch* parent;
    bool last;
} TreeBranch;

static void print_ancestors(const TreeBranch* branch) {
    if (!branch)
        return;
    print_ancestors(branch->parent);
    printf("%s", branch->last ? "    " : "│   ");
}

static void print_tree_prefix(const TreeBranch* branch) {
    if (branch) {
        print_ancestors(branch->parent);
        printf("%s", branch->last ? "└── " : "├── ");
    }
}

static void print_type_expr(const TypeExpr* type) {
    if (!type) {
        printf("inferred");
        return;
    }

    switch (type->kind) {
    case TYPE_INT:
    case TYPE_FLOAT:
    case TYPE_BOOL:
    case TYPE_STRING:
    case TYPE_SIZE_T:
    case TYPE_VOID:
        printf("%s", datatype_str(type->kind));
        break;
    case TYPE_POINTER:
        print_type_expr(type->defi.pointer.base);
        printf("*");
        break;
    default:
        printf("?");
        break;
    }
}

static void print_expr(const Expr* expr, const TreeBranch* branch) {
    print_tree_prefix(branch);
    switch (expr->kind) {
    case EXPR_INT_LIT:
        printf("%" PRId64 "\n", expr->as.ival);
        break;

    case EXPR_FLOAT_LIT:
        printf("%f\n", expr->as.fval);
        break;

    case EXPR_BOOL_LIT:
        printf("%s\n", expr->as.bval ? "true" : "false");
        break;

    case EXPR_STRING_LIT:
        printf("\"%.*s\"\n", expr->as.str.len, expr->as.str.start);
        break;

    case EXPR_IDENT:
        printf("%.*s\n", (int)expr->token.length, expr->token.start);
        break;

    case EXPR_UNARY:
        printf("%s\n", unary_op_str(expr->as.unary.op));
        print_expr(expr->as.unary.operand, &(TreeBranch){branch, true});
        break;

    case EXPR_BINARY:
        printf("%s\n", binary_op_str(expr->as.binary.op));
        print_expr(expr->as.binary.lhs, &(TreeBranch){branch, false});
        print_expr(expr->as.binary.rhs, &(TreeBranch){branch, true});
        break;

    case EXPR_CAST:
        printf("cast to %s\n", datatype_str(expr->as.cast.to));
        print_expr(expr->as.cast.operand, &(TreeBranch){branch, true});
        break;

    case EXPR_CALL: {
        const Expr* callee = expr->as.call.callee;
        if (callee->kind == EXPR_IDENT) {
            printf("call %.*s\n", (int)callee->token.length, callee->token.start);
        } else {
            puts("call");
            print_expr(callee, &(TreeBranch){branch, expr->as.call.args == NULL});
        }
        for (const ExprList* arg = expr->as.call.args; arg; arg = arg->next)
            print_expr(arg->expr, &(TreeBranch){branch, arg->next == NULL});
        break;
    }
    default:
        printf("invalid expression\n");
        break;
    }
}

static void print_stmt_node(const Stmt* stmt, const TreeBranch* branch) {
    print_tree_prefix(branch);

    switch (stmt->kind) {
    case STMT_EXPR:
        printf("%s\n", stmt_kind_str(stmt->kind));
        if (stmt->defi.expr_stmt.expr)
            print_expr(stmt->defi.expr_stmt.expr, &(TreeBranch){branch, 1});
        break;

    case STMT_IF: {
        printf("%s\n", stmt_kind_str(stmt->kind));
        int has_else = stmt->defi.if_stmt.else_body != NULL;
        print_expr(stmt->defi.if_stmt.cond, &(TreeBranch){branch, 0});
        print_stmt_node(stmt->defi.if_stmt.body, &(TreeBranch){branch, !has_else});
        if (has_else)
            print_stmt_node(stmt->defi.if_stmt.else_body, &(TreeBranch){branch, 1});
        break;
    }

    case STMT_WHILE:
        printf("%s\n", stmt_kind_str(stmt->kind));
        print_expr(stmt->defi.while_stmt.cond, &(TreeBranch){branch, 0});
        print_stmt_node(stmt->defi.while_stmt.body, &(TreeBranch){branch, 1});
        break;

    case STMT_RETURN:
        printf("%s\n", stmt_kind_str(stmt->kind));
        if (stmt->defi.return_stmt.value)
            print_expr(stmt->defi.return_stmt.value, &(TreeBranch){branch, true});
        break;

    case STMT_FOR:
        printf("%s\n", stmt_kind_str(stmt->kind));
        print_stmt_node(stmt->defi.for_stmt.declaration, &(TreeBranch){branch, 0});
        print_expr(stmt->defi.for_stmt.cond, &(TreeBranch){branch, 0});
        print_stmt_node(stmt->defi.for_stmt.update, &(TreeBranch){branch, 0});
        print_stmt_node(stmt->defi.for_stmt.body, &(TreeBranch){branch, 1});
        break;

    case STMT_BLOCK: {
        printf("%s\n", stmt_kind_str(stmt->kind));
        for (const Stmt* child = stmt->defi.block_stmt.body; child; child = child->next)
            print_stmt_node(child, &(TreeBranch){branch, child->next == NULL});
        break;
    }

    case STMT_FUNC: {
        if (!stmt->defi.func_stmt.body)
            printf("extern ");
        printf("%s %.*s(", stmt_kind_str(stmt->kind), (int)stmt->defi.func_stmt.name.length,
               stmt->defi.func_stmt.name.start);
        for (const Param* param = stmt->defi.func_stmt.params; param; param = param->next) {
            printf("%.*s: ", (int)param->name.length, param->name.start);
            print_type_expr(param->type);
            if (param->next)
                printf(", ");
        }
        printf(")");
        if (stmt->defi.func_stmt.return_type->kind != TYPE_VOID) {
            printf(": ");
            print_type_expr(stmt->defi.func_stmt.return_type);
        }
        printf("\n");
        if (stmt->defi.func_stmt.body)
            print_stmt_node(stmt->defi.func_stmt.body, &(TreeBranch){branch, true});
        break;
    }

    case STMT_DECLARATION:
        printf("%s %.*s: ", stmt_kind_str(stmt->kind),
               (int)stmt->defi.declaration_stmt.name.length,
               stmt->defi.declaration_stmt.name.start);
        print_type_expr(stmt->defi.declaration_stmt.type);
        printf("\n");
        print_expr(stmt->defi.declaration_stmt.expr, &(TreeBranch){branch, 1});
        break;

    case STMT_ASSIGN:
        printf("%s %.*s\n", stmt_kind_str(stmt->kind),
               (int)stmt->defi.assign_stmt.name.length, stmt->defi.assign_stmt.name.start);
        print_expr(stmt->defi.assign_stmt.value, &(TreeBranch){branch, 1});
        break;

    case STMT_CONTINUE:
    case STMT_BREAK:
        printf("%s\n", stmt_kind_str(stmt->kind));
        break;

    default:
        printf("%s\n", stmt_kind_str(stmt->kind));
        break;
    }
}

void print_stmt(const Stmt* stmt) {
    for (; stmt; stmt = stmt->next)
        print_stmt_node(stmt, NULL);
}
