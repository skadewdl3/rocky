#import "@preview/touying:0.6.1": *
#import "util.typ": *

// The four dates mark changes in how people described a calculation.
#let timeline(events) = {
  let times = events.map(e => text(size: 30pt, weight: "semibold", fill: teal, e.at(0)))
  grid(
    columns: (1fr,) * events.len(), align: center + top, row-gutter: 14pt,
    ..times,
    ..events.map(e => box(width: 100%, height: 20pt, {
      place(left + horizon, line(length: 100%, stroke: 1.8pt + teal))
      place(center + horizon, circle(radius: 6pt, fill: rust))
    })),
    ..events.map(e => text(size: 21pt, weight: "semibold", e.at(1))),
    ..events.map(e => pad(x: 8pt, text(size: 19pt, e.at(2)))),
  )
}

#let tokens(words) = grid(
  columns: (auto,) * words.len(), column-gutter: 17pt, row-gutter: 10pt,
  align: center,
  ..words.map(w => text(size: 26pt, raw(w.first()))),
  ..words.map(w => text(size: 15pt, fill: teal, weight: "medium", w.last())),
)
#let example = [`var next = x + 1;`]

#slide[
  = How would you change a program in 1946?

  #timeline((
    ("1946", [ENIAC], [You'd set switches and connect parts of the machine with cables.]),
    ("1948", [Manchester Baby], [You could store the program in memory along with the data.]),
    ("1949", [EDSAC], [You wrote symbols on paper tape. A loader turned them into machine instructions.]),
    ("1957", [Fortran], [You could write #box[`Y = X + 1`] and let the compiler pick the instructions.]),
  ))
]

#slide[
  = The cat, the dog and the assignment operator

  #rows((1fr, 1.8fr, 1.75fr),
    [], [#note[English]], [#note[Rocky]],
    [], [*The cat follows the dog.*], [*`x = y;`*],
    [*Alphabet* \
    #note[Symbols]], [We spell "cat" with `c`, `a` and `t`.], [We use letters, spaces and the symbols `=` and `;`.],
    [*Syntax* \
    #note[Structure]], [The verb "follows" sits between the subject and the object.], [We put the variable to the left of `=` and the expression to the right.],
    [*Semantics* \
    #note[Meaning]], [The cat walks behind the dog.], [We copy the value of `y` into `x`.],
  )
]

#slide[
  = Which spaces can I get rid of?

  #big[#example]
  #v(12pt)
  Our #source("src/lexer.c")[*lexer*] groups characters into *tokens*. Both `next` and `x` are tokens of the same kind (`IDENTIFIER`), even though we spell them differently.
  #v(14pt)
  #align(center, tokens((
    ("var", "VAR"), ("next", "IDENTIFIER"), ("=", "EQUALS"),
    ("x", "IDENTIFIER"), ("+", "PLUS"), ("1", "INT"), (";", ";"),
  )))
]

#slide[
  = The parser puts the pieces together

  #big[#example]
  #v(10pt)
  #grid(columns: (1.05fr, 1fr), gutter: 36pt, align: horizon,
    [Our #source("src/parser.c")[*parser*] uses the grammar to work out which tokens belong together.

    Follow the line from `next` in the *abstract syntax tree* (AST). It takes you to the `+`, with `x` and `1` just below it.],
    sum-tree((declaration-node([`next`]),), [`x`], [`1`]),
  )
  #question[If I take out the spaces around `+`, what changes in the tree?]
]

#slide[
  = Five divided by two

  We use the same `/` on both sides. The *type* tells us which values we can work with and what division means for those values.

  #v(16pt)
  #grid(columns: (1fr, 1fr), align: center, row-gutter: 14pt,
    [#note[Integer division]], [#note[Floating-point division]],
    [#text(size: 36pt)[`5 / 2`]], [#text(size: 36pt)[`5.0 / 2.0`]],
    [#text(size: 36pt, fill: teal)[`2`]], [#text(size: 36pt, fill: teal)[`2.5`]],
  )
]

#slide[
  = I never gave `next` a type

  #grid(columns: (1fr, 1fr), gutter: 30pt, align: top,
    [
    ```rust
    fn tick(x: u8): u8 {
        var next = x + 1;
        return next;
    }
    ```],
    sum-tree((declaration-node([`next`], type: [`u8`]),), [`x`], [`1`]),
  )
  #v(8pt)
  I did give `x` a type, though. Rocky uses that `u8` to work out the type of `x + 1` and, in turn, of `next`. We call this #source("src/typeinfer.c")[*type inference*].

  Then comes #source("src/sema.c")[*type checking*]. Does the type of `next` match the return type I wrote for `tick`?
]

#slide[
  = LLVM and LLVM IR

  *LLVM* is a collection of tools for building compilers. They share a language called *LLVM IR*, where IR stands for *intermediate representation*.

  #v(12pt)
  Here's how I'd write the addition from `tick` in LLVM IR.

  #big[`%next = add i8 %x, 1`]

  I can use that same line for an x86-64 laptop or an Arm board. LLVM can optimize the IR and then select the instructions for each processor.
]

// Keep the function visible as the representation changes.
#let add-source = [
  ```rust
  fn add(a: u8, b: u8): u8 {
      return a + b;
  }
  ```
]
#let add-tree = sum-tree(
  (
    declaration-node([`add`], type: [`(u8, u8) -> u8`], kind: [FUNCTION]),
    declaration-node([`block`], kind: [BLOCK]),
    declaration-node([`return`], kind: [STATEMENT]),
  ),
  [`a`], [`b`],
)
#let add-ir = [
  ```llvm
  define i8 @add(i8 %a, i8 %b) {
  entry:
    %sum = add i8 %a, %b
    ret i8 %sum
  }
  ```
]
#let compare(left-body, right-body) = grid(
  columns: (1fr, 1fr), gutter: 26pt, align: top,
  text(size: 21pt, left-body),
  text(size: 21pt, right-body),
)
#slide[
  = How the lexer sees `add`

  #text(size: 25pt, add-source)
  #v(8pt)
  #note[Token kinds in source order]
  ```
  FN IDENTIFIER ( IDENTIFIER : u8 , IDENTIFIER : u8 ) : u8 {
      RETURN IDENTIFIER PLUS IDENTIFIER ;
  } EOF
  ```
]

#slide[
  = The syntax tree for `add`

  #compare(add-source, add-tree)
]

#slide[
  = Our first go at LLVM IR for `add`

  #compare(add-tree, [
    #note[One way to write it in LLVM IR]
    #v(14pt)
    #add-ir

    We give the sum a name, `%sum`, so we can return it with `ret`.

    #question[I wrote `u8` three times. Where did the `u` go?]
  ])
]

// The section dividers do not advance the content slide counter.
#let chapter(n, name) = focus-slide[
  #link(repo + "/issues/" + str(n))[#text(size: 21pt, fill: mint)[Rocky issue \##n]]
  #v(12pt)
  #heading(level: 1, outlined: true, bookmarked: true, text(size: 36pt, weight: "bold", name))
]
