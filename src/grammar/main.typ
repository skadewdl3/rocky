#import "ebnf.typ": *

#set text(lang: "en")
#show: ebnf-headings

#metadata((
  title: "Rocky Language Grammar",
  description: "The formal grammar for Rocky source code.",
))<docs-config>

= Rocky Language Grammar

This grammar describes the syntax accepted by the Rocky lexer and parser.
Rules for array bounds, field names, and pointer use are checked after parsing.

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

== Types

#ebnf(
  rule(<type>, [type], seq(<base-type>, rep("*"))),
  rule(<base-type>, [base-type], alt(<primitive-type>, <identifier>, <array-type>)),
  rule(<primitive-type>, [primitive-type], alt(<integer-type>, <float-type>, "bool", "string")),
  rule(<array-type>, [array-type], seq("[", <type>, ";", <integer>, "]", cmt([The length must be positive.]))),
  rule(<integer-type>, [integer-type], alt("i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "usize")),
  rule(<float-type>, [float-type], alt("f32", "f64")),
)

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

== Reading tokens

The lexer accepts spaces, tabs, carriage returns, line feeds, and #raw("//")
comments between tokens. It uses the longest matching token. Write
#raw("- -x") with a space because #raw("--") is a decrement token. Identifiers
use ASCII letters and digits. Reserved words and built-in type names cannot
be identifiers.

The lexer rejects a raw line break in a #ref(<string-literal>). It keeps each
escape as written in the token. A later lowering step converts escapes to bytes.

== Control flow <statement>

The parser requires all three parts of a #raw("for") loop. In a chain of
nested #raw("if") statements, it pairs each #raw("else") with the nearest
unmatched #raw("if").

== Array use <array-type>

An array length must be positive. Arrays do not decay to pointers. Indexing
requires an array and a #raw("usize") index. Pointer arithmetic is invalid.
