#set text(lang: "en")

#metadata((
  title: "Rocky Language Grammar",
  description: "The formal grammar for Rocky source code.",
))<docs-config>

= Rocky Language Grammar

This grammar describes the syntax accepted by the current lexer and parser.
Type rules such as array bounds, valid field names, and allowed pointer use are
checked after parsing.

```ebnf
program          = declaration* ;

declaration      = variable-declaration
                 | function-declaration
                 | extern-function-declaration
                 | struct-declaration
                 | extern-struct-declaration ;

variable-declaration = "var" identifier [ ":" type ] "=" expression ";" ;
variable-declaration-init = "var" identifier [ ":" type ] "=" expression ;

function-declaration = "fn" identifier "(" [ parameters ] ")"
                       [ ":" type ] block ;
extern-function-declaration = "extern" "fn" identifier "(" [ parameters ] ")"
                              [ ":" type ] ";" ;
parameters       = parameter { "," parameter } [ "," ] ;
parameter        = identifier ":" type ;

struct-declaration = "struct" identifier "{" [ fields ] "}" ";" ;
extern-struct-declaration = "extern" "struct" identifier "{" [ fields ] "}" ";" ;
fields           = field { "," field } [ "," ] ;
field            = identifier ":" type ;

type             = base-type { "*" } ;
base-type        = primitive-type | identifier | array-type ;
primitive-type   = "i8" | "i16" | "i32" | "i64"
                 | "u8" | "u16" | "u32" | "u64" | "usize"
                 | "f32" | "f64" | "bool" | "string" ;
array-type       = "[" type ";" integer "]" ;

block            = "{" statement* "}" ;
statement        = block
                 | ";"
                 | variable-declaration
                 | assignment ";"
                 | expression ";"
                 | "if" "(" expression ")" statement [ "else" statement ]
                 | "while" "(" expression ")" statement
                 | "for" "(" for-initializer ";" expression ";" assignment ")" statement
                 | "return" [ expression ] ";"
                 | "break" ";"
                 | "continue" ";" ;

for-initializer  = variable-declaration-init | assignment ;
assignment       = expression ( "=" | "+=" | "-=" ) expression
                 | expression ( "++" | "--" ) ;

expression       = logical-or ;
logical-or       = logical-and { "||" logical-and } ;
logical-and      = equality { "&&" equality } ;
equality         = ordering { ( "==" | "!=" ) ordering } ;
ordering         = bit-or { ( "<" | ">" | "<=" | ">=" ) bit-or } ;
bit-or           = bit-xor { "|" bit-xor } ;
bit-xor          = bit-and { "^" bit-and } ;
bit-and          = shift { "&" shift } ;
shift            = additive { ( "<<" | ">>" ) additive } ;
additive         = multiplicative { ( "+" | "-" ) multiplicative } ;
multiplicative   = unary { ( "*" | "/" | "%" ) unary } ;
unary            = ( "-" | "~" | "!" | "&" | "*" ) unary | postfix ;
postfix          = primary { call | field-access | indexing | cast } ;
call             = "(" [ arguments ] ")" ;
arguments        = expression { "," expression } [ "," ] ;
field-access     = "." identifier ;
indexing         = "[" expression "]" ;
cast             = "as" cast-type ;
cast-type        = integer-type | float-type | "bool" ;
integer-type     = "i8" | "i16" | "i32" | "i64"
                 | "u8" | "u16" | "u32" | "u64" | "usize" ;
float-type       = "f32" | "f64" ;

primary          = integer | float | boolean | string-literal | identifier
                 | array-literal | struct-literal | "(" expression ")" ;
array-literal    = "[" [ arguments ] "]" ;
struct-literal   = identifier "{" [ field-initializers ] "}" ;
field-initializers = field-initializer { "," field-initializer } [ "," ] ;
field-initializer = identifier ":" expression ;
boolean          = "true" | "false" ;

integer          = digit { digit } ;
float            = digit+ "." digit* [ exponent ] | digit+ exponent ;
exponent         = ( "e" | "E" ) [ "+" | "-" ] digit+ ;
string-literal   = "\"" { string-character | escape } "\"" ;
string-character = any character except quote, backslash, LF, or CR ;
escape           = "\\" ( "\\" | "\"" | "n" | "r" | "t" | "0" ) ;
identifier       = ( letter | "_" ) { letter | digit | "_" } ;
digit            = "0" | "1" | "2" | "3" | "4" | "5" | "6" | "7" | "8" | "9" ;
letter           = "A" … "Z" | "a" … "z" ;
```

The lexer accepts spaces, tabs, carriage returns, line feeds, and `//` line
comments between tokens. It uses longest-match tokens. Unary minus needs a
space in `- -x`, because `--` is a decrement token. Identifiers use ASCII
letters and digits and cannot use reserved words or built-in type names. A
string cannot contain a raw line break. The lexer accepts only the escapes
listed above and keeps their source spelling in the string token. A later
lowering step must convert those escapes to string bytes.

The parser requires all three parts of a `for` loop. In a chain of nested
`if` statements, the parser pairs each `else` with the nearest unmatched `if`.

The grammar uses a `+` after `digit` to mean one or more digits. An array
length must be positive. Arrays do not decay to pointers. Indexing requires
an array and a `usize` index. Pointer arithmetic is invalid.
