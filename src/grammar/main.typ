#import "ebnf.typ": *

#set text(lang: "en")
#show: ebnf-headings

#metadata((
  title: "Rocky Language Grammar",
  description: "The formal grammar for Rocky source code.",
))<docs-config>

= Rocky Language Grammar

Select a rule name on the right of an arrow to go to its definition. Select a linked rule name on the left to see its examples.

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

== Types

#ebnf(
  rule(<type>, [type], seq(<base-type>, rep("*"))),
  rule(<base-type>, [base-type], alt(<primitive-type>, <identifier>, <array-type>)),
  rule(<primitive-type>, [primitive-type], alt(<integer-type>, <float-type>, "bool", "string")),
  rule(<array-type>, [array-type], seq("[", <type>, ";", <integer>, "]", cmt([The length must be positive.]))),
  rule(<integer-type>, [integer-type], alt("i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "usize")),
  rule(<float-type>, [float-type], alt("f32", "f64")),
)

=== Type examples <array-type>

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

Array subscripts require a #raw("usize") index. Arrays do not decay to pointers, and Rocky rejects pointer arithmetic.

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

=== Statement examples <statement>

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

In #raw("pick"), #raw("else") belongs to the inner #raw("if"). The parser pairs it with the nearest unmatched #raw("if").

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

=== Operator examples <expression>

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

Rocky reads #raw("true == 2 < 3") as #raw("true == (2 < 3)").

=== Calls, access, casts, and literals <postfix>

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

=== Token examples <string-literal>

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

The lexer takes the longest matching token. Write #raw("- -x") with a space because #raw("--") is one token. The lexer preserves the spelling of string escapes for later processing.
