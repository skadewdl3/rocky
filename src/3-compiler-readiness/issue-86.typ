#import "@preview/touying:0.6.1": *
#import "util.typ": *

#chapter(86, [Scalar types])

#slide[
  = I have eight ones. What number is that?

  #bits()
  #question[Can we agree on what happens if I divide it by 2?]
]

#slide[
  = If you said 255, you read it as a `u8`

  #bits(high: "128", total: [`u8` #h(12pt) `128 + 127 = 255`])
  #v(43pt)
]

#slide[
  = If you said `-1`, you read it as an `i8`

  #bits(high: "-128", total: [`i8` #h(12pt) `-128 + 127 = -1`])
  #v(43pt)
]

#slide[
  = Now we have to pick a division instruction

  #rows((1.2fr, 1.2fr, 1.65fr),
    [*Rocky value*], [*LLVM type*], [*Integer division by 2*],
    [`u8` #h(12pt) 255], [`i8`], [`255 / 2` gives 127],
    [`i8` #h(12pt) `-1`], [`i8`], [`-1 / 2` gives 0],
  )
  #v(10pt)
  Either way, LLVM sees an `i8`. We still need the Rocky type to decide whether to use unsigned division (`udiv`) or signed division (`sdiv`).
]
