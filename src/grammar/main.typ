#import "ebnf.typ": *

#set text(lang: "en")
#show: ebnf-headings

#metadata((
  title: "Rocky Language Grammar",
  description: "The formal grammar for Rocky source code.",
))<docs-config>

= Rocky Language Grammar

== Grammar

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

  rule(<type>, [type], seq(<base-type>, rep("*"))),
  rule(<base-type>, [base-type], alt(<primitive-type>, <identifier>, <array-type>)),
  rule(<primitive-type>, [primitive-type], alt(<integer-type>, <float-type>, "bool", "string")),
  rule(<array-type>, [array-type], seq("[", <type>, ";", <integer>, "]", cmt([The length must be positive.]))),
  rule(<integer-type>, [integer-type], alt("i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "usize")),
  rule(<float-type>, [float-type], alt("f32", "f64")),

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

== Examples

Select a rule name on the left in the grammar to open its example. Select the example heading to return to the rule.

=== program <program>

```rocky
var limit: i32 = 4;
extern fn report(value: i32);

fn main() {
    report(limit);
}
```

=== declaration <declaration>

```rocky
var limit: i32 = 4;
fn reset() {}
extern fn report(value: i32);
struct Point { x: i32, y: i32 };
extern struct Color { r: u8, g: u8, b: u8, a: u8 };
```

=== variable-declaration <variable-declaration>

```rocky
var limit: i32 = 4;
var ready = true;
```

=== variable-declaration-init <variable-declaration-init>

#raw("var i: i32 = 0") · #raw("var ready = true")

=== function-declaration <function-declaration>

```rocky
fn sum(a: i32, b: i32): i32 { return a + b; }
fn reset() {}
```

=== extern-function-declaration <extern-function-declaration>

```rocky
extern fn read_value(): i32;
extern fn report(value: i32);
```

=== parameters <parameters>

#raw("a: i32, b: i32") · #raw("a: i32, b: i32,")

=== parameter <parameter>

#raw("value: i32") · #raw("index: usize")

=== struct-declaration <struct-declaration>

#raw("struct Point { x: i32, y: i32, };")

=== extern-struct-declaration <extern-struct-declaration>

#raw("extern struct Color { r: u8, g: u8, b: u8, a: u8 };")

=== fields <fields>

#raw("x: i32, y: i32") · #raw("x: i32, y: i32,")

=== field <field>

#raw("x: i32") · #raw("samples: [i32; 2]")

=== type <type>

#raw("i32") · #raw("Point*") · #raw("i32**") · #raw("[i32; 2]*") · #raw("[i32*; 2]")

=== base-type <base-type>

#raw("i32") · #raw("Point") · #raw("[Point; 2]")

=== primitive-type <primitive-type>

#raw("i32") · #raw("f64") · #raw("bool") · #raw("string")

=== array-type <array-type>

#raw("[i32; 2]") · #raw("[[i32; 2]; 3]")

=== integer-type <integer-type>

#raw("i32") · #raw("u8") · #raw("usize")

=== float-type <float-type>

#raw("f32") · #raw("f64")

=== block <block>

#raw("{}") · #raw("{ var n = 1; n++; }")

=== statement <statement>

```rocky
fn count(limit: i32): i32 {
    ;
    { 1 + 2; }
    var total = 0;
    var i = 0;
    while (i < limit) {
        i++;
        if (i == 2) continue;
        if (i == 4) break;
        else total += i;
    }
    for (i = 0; i < limit; i += 1) total += i;
    return total;
}

fn stop() { return; }
```

In nested conditional statements, #raw("else") belongs to the nearest unmatched #raw("if").

=== for-initializer <for-initializer>

#raw("var i: i32 = 0") · #raw("i = 0")

=== assignment <assignment>

#raw("total = 0") · #raw("total += 1") · #raw("total -= 1") · #raw("total++") · #raw("total--")

=== expression <expression>

#raw("x + y * 2") · #raw("ready && x < y")

=== logical-or <logical-or>

#raw("ready || finished")

=== logical-and <logical-and>

#raw("ready && x < y")

=== equality <equality>

#raw("x == y") · #raw("x != y") · #raw("true == 2 < 3")

The last example groups as #raw("true == (2 < 3)").

=== ordering <ordering>

#raw("x < y") · #raw("x > y") · #raw("x <= y") · #raw("x >= y")

=== bit-or <bit-or>

#raw("x | y")

=== bit-xor <bit-xor>

#raw("x ^ y")

=== bit-and <bit-and>

#raw("x & y")

=== shift <shift>

#raw("x << 1") · #raw("x >> 1")

=== additive <additive>

#raw("x + y") · #raw("x - y - 1")

=== multiplicative <multiplicative>

#raw("x * y") · #raw("x / 2") · #raw("x % 3")

=== unary <unary>

#raw("-x") · #raw("~x") · #raw("!ready") · #raw("&x") · #raw("*address")

=== postfix <postfix>

#raw("origin().x") · #raw("points[index].x as f64")

=== call <call>

#raw("origin()") · #raw("sum(x, y,)")

=== arguments <arguments>

#raw("x, y + 1") · #raw("x, y + 1,")

=== field-access <field-access>

#raw(".x") · #raw(".color")

For example, #raw("point.x") uses #raw("point") as its base.

=== indexing <indexing>

#raw("[index]") · #raw("[0]")

For example, #raw("points[index]") requires a #raw("usize") index.

=== cast <cast>

#raw("as i32") · #raw("as f64")

For example, #raw("3.9 as i32 as f64") applies the casts from left to right.

=== cast-type <cast-type>

#raw("i32") · #raw("f64") · #raw("bool")

=== primary <primary>

#raw("42") · #raw("1.5") · #raw("true") · #raw("\"point\"") · #raw("point") · #raw("[1, 2]") · #raw("Point { x: 1, y: 2 }") · #raw("(x + y)")

=== array-literal <array-literal>

#raw("[1, 2]") · #raw("[1, 2,]")

=== struct-literal <struct-literal>

#raw("Point { x: 1, y: 2 }") · #raw("Point { x: 1, y: 2, }")

=== field-initializers <field-initializers>

#raw("x: 1, y: 2") · #raw("x: 1, y: 2,")

=== field-initializer <field-initializer>

#raw("x: 1") · #raw("y: x + 2")

=== boolean <boolean>

#raw("true") · #raw("false")

=== integer <integer>

#raw("0") · #raw("42")

=== float <float>

#raw("10.") · #raw("1.25") · #raw("2e3") · #raw("3.5E-2")

=== exponent <exponent>

#raw("e3") · #raw("E-2") · #raw("e+1")

=== string-literal <string-literal>

#raw("\"point\"") · #raw("\"first\\nsecond\"") · #raw("\"\\\"quote\\\"\"")

=== string-character <string-character>

#raw("p") · #raw("7") · #raw(" ")

The last example is a space.

=== escape <escape>

#raw("\\n") · #raw("\\r") · #raw("\\t") · #raw("\\0") · #raw("\\\"") · #raw("\\\\")

=== identifier <identifier>

#raw("point") · #raw("_count2") · #raw("sum_total")

=== digit <digit>

#raw("0") · #raw("7") · #raw("9")

=== letter <letter>

#raw("A") · #raw("x") · #raw("Z")
