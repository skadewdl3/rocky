#import "ebnf.typ": *

#set text(lang: "en")
#show: ebnf-headings

#metadata((
  title: "Rocky Language Grammar",
  description: "The formal grammar for Rocky source code.",
))<docs-config>

= Rocky Language Grammar

The lexer in #raw("src/lexer.c") turns source text into tokens. The parser in
#raw("src/parser.c") builds an abstract syntax tree (AST) from those tokens.
Semantic analysis later resolves names and checks types, field access, and
pointer operations. Run #raw("build/rocky --dump-ast example.rocky") to inspect
the tree for a source file.

In the parser, #raw("peek") looks at the next token and #raw("advance")
consumes it. #raw("expect") consumes a required token or reports a syntax error.

Select a rule name on the right of an arrow to go to its definition. Rules
with additional notes link to those notes from the name on the left.

== Declarations

#ebnf(
  rule(<program>, [program], rep(<declaration>)),
  rule(<declaration>, [declaration], alt(
    <variable-declaration>, <function-declaration>, <extern-function-declaration>,
    <struct-declaration>, <extern-struct-declaration>,
  )),
  rule(<variable-declaration>, [variable-declaration], seq(<variable-declaration-init>, ";")),
  rule(<variable-declaration-init>, [variable-declaration-init], seq(
    "var", <identifier>, opt(seq(":", <type>)), "=", <expression>,
  )),
  rule(<function-declaration>, [function-declaration], seq(
    "fn", <identifier>, "(", opt(<parameters>), ")", opt(seq(":", <type>)), <block>,
  )),
  rule(<extern-function-declaration>, [extern-function-declaration], seq(
    "extern", "fn", <identifier>, "(", opt(<parameters>), ")", opt(seq(":", <type>)), ";",
  )),
  rule(<parameters>, [parameters], seq(<parameter>, rep(seq(",", <parameter>)), opt(","))),
  rule(<parameter>, [parameter], seq(<identifier>, ":", <type>)),
  rule(<struct-declaration>, [struct-declaration], seq("struct", <identifier>, "{", opt(<fields>), "}", ";")),
  rule(<extern-struct-declaration>, [extern-struct-declaration], seq("extern", <struct-declaration>)),
  rule(<fields>, [fields], seq(<field>, rep(seq(",", <field>)), opt(","))),
  rule(<field>, [field], seq(<identifier>, ":", <type>)),
)

=== Program examples <program>

A #ref(<program>) is a list of top-level #ref(<declaration>) items.
#raw("parse_program") calls #raw("parse_top_level") until it reaches the end
of input. The next keyword selects a variable, function, or struct.
After #raw("extern"), the parser looks at the next token to distinguish an
external struct from an external function.

```rocky
var limit: i32 = 4;
var ready = true;

struct Point { x: i32, y: i32, };
extern struct Color { r: u8, g: u8, b: u8, a: u8 };
extern fn make_color(r: u8, g: u8, b: u8): Color;

fn sum(a: i32, b: i32,): i32 {
    return a + b;
}

fn main() {
    sum(limit, 2);
}
```

- A #ref(<variable-declaration>) ends at the semicolon. Its
  #ref(<variable-declaration-init>) is the part before the semicolon,
  such as #raw("var ready = true"). The initializer is required.
  The type annotation is optional, and semantic analysis can infer it.
- A #ref(<function-declaration>) ends with a #ref(<block>).
  An #ref(<extern-function-declaration>) ends with a semicolon.
  #raw("a: i32, b: i32,") is a #ref(<parameters>) list.
  #raw("a: i32") is one #ref(<parameter>). The list can be empty as in
  #raw("main()"), and a comma can follow its final parameter.
- A #ref(<struct-declaration>) and an #ref(<extern-struct-declaration>)
  both end with a semicolon after the closing brace. #raw("x: i32, y: i32,")
  is a #ref(<fields>) list, and #raw("x: i32") is one #ref(<field>).
  #raw("parse_params") reads both function parameters and struct fields.
  It uses parentheses for parameters and braces for fields.

== Types

#ebnf(
  rule(<type>, [type], seq(<base-type>, rep("*"))),
  rule(<base-type>, [base-type], alt(<primitive-type>, <identifier>, <array-type>)),
  rule(<primitive-type>, [primitive-type], alt(<integer-type>, <float-type>, "bool", "string")),
  rule(<array-type>, [array-type], seq("[", <type>, ";", <integer>, "]", cmt([The length must be positive.]))),
  rule(<integer-type>, [integer-type], alt("i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "usize")),
  rule(<float-type>, [float-type], alt("f32", "f64")),
)

=== Type and array examples <array-type>

#raw("parse_type_expr") reads a #ref(<base-type>), such as the
#ref(<primitive-type>) #raw("i32"), the record name #raw("Point"), or the
#ref(<array-type>) #raw("[Point; 2]"). It then wraps the base once per
trailing asterisk to form a #ref(<type>). For example, #raw("[i32; 2]*")
is a pointer to an array, and #raw("[i32*; 2]") is an array of pointers.

```rocky
struct Point { x: i32, y: i32 };

fn read(points: [Point; 2], index: usize): i32 {
    var point: Point = points[index];
    var address: i32* = &point.x;
    var indirect: i32** = &address;
    return **indirect;
}

fn corner(grid: [[i32; 2]; 2]): i32 {
    return grid[1][0];
}
```

#raw("usize") and #raw("i32") are examples of #ref(<integer-type>).
#raw("f32") and #raw("f64") are examples of #ref(<float-type>). The token
examples above also use the primitive types #raw("bool") and #raw("string").

The parser reads the array element type recursively, which permits the
nested array in #raw("corner"). It rejects #raw("[i32; 0]") because the
length must be positive, and #raw("[i32; 1 + 1]") because it requires an
integer token for the length. Semantic analysis requires an array and a
#raw("usize") index for subscripting. Arrays do not decay to pointers, and
pointer arithmetic is invalid.

== Statements

#ebnf(
  rule(<block>, [block], seq("{", rep(<statement>), "}")),
  rule(<statement>, [statement], alt(
    <block>,
    ";",
    <variable-declaration>,
    seq(<assignment>, ";"),
    seq(<expression>, ";"),
    seq("if", "(", <expression>, ")", <statement>, opt(seq("else", <statement>))),
    seq("while", "(", <expression>, ")", <statement>),
    seq("for", "(", <for-initializer>, ";", <expression>, ";", <assignment>, ")", <statement>),
    seq("return", opt(<expression>), ";"),
    seq("break", ";"),
    seq("continue", ";"),
  )),
  rule(<for-initializer>, [for-initializer], alt(<variable-declaration-init>, <assignment>)),
  rule(<assignment>, [assignment], alt(
    seq(<expression>, grp(alt("=", "+=", "-=")), <expression>),
    seq(<expression>, grp(alt("++", "--"))),
  )),
)

=== Control flow <statement>

#raw("parse_stmt_kind") selects a #ref(<statement>) from its first token.
#raw("parse_block") reads statements until the closing brace. For other
statements that begin with an expression, #raw("parse_expr_stmt") reads the
expression first, then checks for an assignment operator or a semicolon.

```rocky
fn tally(limit: i32): i32 {
    ;                       // Empty statement
    { 1 + 2; }             // Block with an expression statement
    var total: i32 = 0;
    var i: i32 = 0;
    total = 0;
    total += 1;
    total -= 1;
    total++;
    total--;

    while (i < limit) {
        i++;
        if (i == 2) continue;
        if (i == 4) break;
        total += i;
    }

    for (var j: i32 = 0; j < limit; j++) {
        total += j;
    }
    for (i = 0; i < limit; i += 1) total += i;
    return total;
}

fn stop() { return; }

fn pick(outer: bool, inner: bool): i32 {
    if (outer)
        if (inner) return 1;
        else return 2;
    return 0;
}
```

#raw("finish_assignment") creates a #ref(<assignment>) node. For
#raw("total++") and #raw("total--"), it records the operator and inserts
an integer value of one. Assignment operators are read by the statement
parser, so #raw("x = y") cannot serve as a value inside another expression.

#raw("parse_for") requires an initializer, a condition, and an update.
The #ref(<for-initializer>) is either a variable declaration or an assignment,
as the two loops show. The update is an assignment and has no semicolon
before the closing parenthesis. The loop body can be one statement or a block.

#raw("parse_if") reads its body before it checks for #raw("else"). In
#raw("pick"), the #raw("else") therefore belongs to the inner #raw("if").
Semantic analysis checks where #raw("break") and #raw("continue") can appear
and whether #raw("return") needs a value.

== Expressions

#ebnf(
  rule(<expression>, [expression], <logical-or>),
  rule(<logical-or>, [logical-or], seq(<logical-and>, rep(seq("||", <logical-and>)))),
  rule(<logical-and>, [logical-and], seq(<equality>, rep(seq("&&", <equality>)))),
  rule(<equality>, [equality], seq(<ordering>, rep(seq(grp(alt("==", "!=")), <ordering>)))),
  rule(<ordering>, [ordering], seq(<bit-or>, rep(seq(grp(alt("<", ">", "<=", ">=")), <bit-or>)))),
  rule(<bit-or>, [bit-or], seq(<bit-xor>, rep(seq("|", <bit-xor>)))),
  rule(<bit-xor>, [bit-xor], seq(<bit-and>, rep(seq("^", <bit-and>)))),
  rule(<bit-and>, [bit-and], seq(<shift>, rep(seq("&", <shift>)))),
  rule(<shift>, [shift], seq(<additive>, rep(seq(grp(alt("<<", ">>")), <additive>)))),
  rule(<additive>, [additive], seq(<multiplicative>, rep(seq(grp(alt("+", "-")), <multiplicative>)))),
  rule(<multiplicative>, [multiplicative], seq(<unary>, rep(seq(grp(alt("*", "/", "%")), <unary>)))),
  rule(<unary>, [unary], alt(seq(grp(alt("-", "~", "!", "&", "*")), <unary>), <postfix>)),
  rule(<postfix>, [postfix], seq(<primary>, rep(alt(<call>, <field-access>, <indexing>, <cast>)))),
  rule(<call>, [call], seq("(", opt(<arguments>), ")")),
  rule(<arguments>, [arguments], seq(<expression>, rep(seq(",", <expression>)), opt(","))),
  rule(<field-access>, [field-access], seq(".", <identifier>)),
  rule(<indexing>, [indexing], seq("[", <expression>, "]")),
  rule(<cast>, [cast], seq("as", <cast-type>)),
  rule(<cast-type>, [cast-type], alt(<integer-type>, <float-type>, "bool")),
  rule(<primary>, [primary], alt(
    <integer>, <float>, <boolean>, <string-literal>, <identifier>,
    <array-literal>, <struct-literal>, seq("(", <expression>, ")"),
  )),
  rule(<array-literal>, [array-literal], seq("[", opt(<arguments>), "]")),
  rule(<struct-literal>, [struct-literal], seq(<identifier>, "{", opt(<field-initializers>), "}")),
  rule(<field-initializers>, [field-initializers], seq(
    <field-initializer>, rep(seq(",", <field-initializer>)), opt(","),
  )),
  rule(<field-initializer>, [field-initializer], seq(<identifier>, ":", <expression>)),
)

=== Operator precedence <expression>

The grammar shows a separate rule for each priority level.
#raw("parse_expr") uses one loop with binding powers, which are numbers
that control which operators join their operands first. #raw("parse_prefix")
reads the first operand. The loop then accepts postfix operations and binary
operators that bind tightly enough. The parser builds left-associated binary
trees, so #raw("x - y - 1") groups as #raw("(x - y) - 1").

#table(
  columns: (auto, 1fr),
  align: left,
  table.header([Rule], [Rocky example]),
  ref(<logical-or>), raw("ready || false"),
  ref(<logical-and>), raw("ready && true"),
  ref(<equality>), raw("true == 2 < 3"),
  ref(<ordering>), raw("x <= y"),
  ref(<bit-or>), raw("x | y"),
  ref(<bit-xor>), raw("x ^ y"),
  ref(<bit-and>), raw("x & y"),
  ref(<shift>), raw("x << 1 >> 1"),
  ref(<additive>), raw("x + y * 2 - 3"),
  ref(<multiplicative>), raw("(x / 2) % 3"),
  ref(<unary>), [#raw("-x"), #raw("~y"), #raw("!ready"), #raw("&x"), #raw("*address")],
)

```rocky
fn operators(x: i32, y: i32, ready: bool): bool {
    var arithmetic = x + y * 2 - 3;
    var remainder = (x / 2) % 3;
    var mask = (x | y ^ 3 & 7) << 1 >> 1;
    var status = true == 2 < 3 && ready || false;
    var negative = -x;
    var bits = ~y;
    var address: i32* = &arithmetic;
    var value = *address;
    return !status || (negative < bits && value != remainder && mask >= 0);
}
```

Multiplication groups before addition in #raw("x + y * 2"). Ordering groups
before equality, so #raw("true == 2 < 3") means #raw("true == (2 < 3)").
Parentheses set a different grouping, as in #raw("(x / 2) % 3").
For a negative numeric literal such as #raw("-42"), the parser folds the
sign into the literal node when it can. For #raw("-x"), it creates a unary node.

=== Calls, access, casts, and literals <postfix>

#raw("parse_prefix") reads a #ref(<primary>) such as a literal, a name, or a
parenthesized expression. The #ref(<postfix>) loop can then attach a
#ref(<call>), #ref(<field-access>), #ref(<indexing>), or #ref(<cast>) to the
expression it has built.

```rocky
struct Point { x: i32, y: i32 };

fn sum(a: i32, b: i32): i32 {
    return a + b;
}

fn origin(): Point {
    return Point { x: 0, y: 0 };
}

fn sample(index: usize): f64 {
    var points: [Point; 2] = [origin(), Point { x: 7, y: 8, },];
    var count = 3.9 as i32 as f64;
    var ready = 1 as bool;
    if (ready) return sum(points[index].x, origin().y,) as f64;
    return count;
}
```

- #raw("origin()") is a #ref(<call>) with no arguments.
  #raw("points[index].x, origin().y,") is an #ref(<arguments>) list with a
  trailing comma. #raw("parse_expr_list") also reads the elements of an
  #ref(<array-literal>).
- #raw("Point { x: 7, y: 8, }") is a #ref(<struct-literal>).
  #raw("parse_prefix") recognizes a struct literal when a name is followed by
  an opening brace. #raw("parse_field_values") reads its
  #ref(<field-initializers>) list. #raw("x: 7") is one #ref(<field-initializer>).
- #raw("points[index].x") adds an index and then a field access.
  #raw("origin().y") adds a call and then a field access. Each new node uses
  the previous expression as its base.
- #raw("3.9 as i32 as f64") adds two casts from left to right.
  A #ref(<cast-type>) must be a built-in integer type, float type, or
  #raw("bool"). The parser rejects #raw("value as string") at the cast.
  Semantic analysis checks whether the operand can convert to the target type.

== Tokens

#ebnf(
  rule(<boolean>, [boolean], alt("true", "false")),
  rule(<integer>, [integer], plus(<digit>)),
  rule(<float>, [float], alt(
    seq(plus(<digit>), ".", rep(<digit>), opt(<exponent>)),
    seq(plus(<digit>), <exponent>),
  )),
  rule(<exponent>, [exponent], seq(grp(alt("e", "E")), opt(alt("+", "-")), plus(<digit>))),
  rule(<string-literal>, [string-literal], seq(lit("\""), rep(alt(<string-character>, <escape>)), lit("\""))),
  rule(<string-character>, [string-character], exc(
    spec([any character]), grp(alt("\"", "\\", spec([line feed]), spec([carriage return]))),
  )),
  rule(<escape>, [escape], seq(lit("\\"), grp(alt("\\", "\"", "n", "r", "t", "0")))),
  rule(<identifier>, [identifier], seq(grp(alt(<letter>, "_")), rep(alt(<letter>, <digit>, "_")))),
  rule(<digit>, [digit], alt("0", "1", "2", "3", "4", "5", "6", "7", "8", "9")),
  rule(<letter>, [letter], spec([ASCII A to Z or a to z])),
)

=== Token examples

The lexer accepts spaces, tabs, carriage returns, line feeds, and #raw("//")
comments between tokens. It uses the longest matching token. Write
#raw("- -x") with a space because #raw("--") is a decrement token. Identifiers
use ASCII letters and digits. Reserved words and built-in type names cannot
be identifiers.

The lexer rejects a raw line break in a #ref(<string-literal>). It keeps each
escape as written in the token. A later lowering step converts escapes to bytes.

```rocky
fn tokens() {
    var _count2 = 42;                     // Integer and identifier
    var unit: f64 = 10.;                  // Decimal point with no trailing digit
    var scale: f64 = 1.25;
    var thousands: f64 = 2e3;             // Exponent with no decimal point
    var fraction: f64 = 3.5E-2;           // Signed exponent
    var enabled: bool = true;
    var disabled: bool = false;
    var message = "first\nsecond\t\"quote\"\\\r\0";
}
```

The lexer's #raw("number") function starts at a #ref(<digit>). It returns an
#ref(<integer>) unless it sees a decimal point or an #ref(<exponent>), which
make the token a #ref(<float>). An exponent requires a digit, so
#raw("2e+") fails in the lexer. A sign before the number itself, as in
#raw("-42"), is a separate token.

The #ref(<identifier>) above starts with an underscore and contains
#ref(<letter>) and #ref(<digit>) characters. The lexer recognizes the
#ref(<boolean>) literals #raw("true") and #raw("false") as keywords. In
#raw("\"first\\nsecond\""), #raw("f") is a #ref(<string-character>) and
#raw("\\n") is an #ref(<escape>) inside the #ref(<string-literal>).
