#import "@preview/touying:0.6.1": *
#import "util.typ": *

#chapter(98, [Integer arithmetic])

#slide[
  = Surely `x + 1` is bigger than `x`

  #align(center)[
    #text(size: 29pt)[
      ```
      fn grows(x: u8): bool {
          return x + 1 > x;
      }
      ```
    ]
  ]

  #question[When can LLVM get away with just `return true;`?]
]

#slide[
  = Any chance I could borrow a ninth bit? #emoji.face.think

  #align(center, text(size: 32pt, table(
    columns: (52pt, 40pt, auto, 145pt), align: (right, center, left, right),
    stroke: none, inset: (y: 9pt, x: 0pt),
    [], [], [`1111 1111`], [255],
    [+], [], [`0000 0001`], [1],
    table.hline(stroke: 1.3pt + ink),
    [], [#text(fill: rust, weight: "bold")[`1`]], [#text(fill: teal)[`0000 0000`]], [256],
  )))
  #v(6pt)
  If we let the sum wrap around to 0, `grows(255)` returns `false`. If we trap on overflow, we never even get to the comparison.
]

#slide[
  = What did we tell LLVM about overflow?

  #note[LLVM 22.1.6 after optimization]
  #rows((1.05fr, 1.47fr, 1.2fr),
    [*Addition*], [*What LLVM kept*], [*Meaning*],
    [`add i8`], [`icmp ne i8 %x, -1`], [`x != 255`],
    [`add nuw i8`], [`ret i1 true`], [Always true],
  )
  #v(9pt)
  With `nuw` (no unsigned wrap), we're telling LLVM it can assume the sum fits. That's why it can throw away the comparison.

  #question[There's that `-1` again. Which input is LLVM checking for?]
]
