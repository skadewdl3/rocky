#import "@preview/touying:0.6.1": *
#import "util.typ": *

#chapter(104, [Calling C from Rocky])

#slide[
  = Back to Pong

  #big[`ClearBackground(black);`]

  All I want here is a black background for #source("examples/pong.rocky")[Pong]. The function that draws it lives in raylib, which is written in C.

  #v(12pt)
  How do we arrange the four bytes of a color, and where will the C function look for them? The *C application binary interface (ABI)* gives us the rules for both.
]

#slide[
  = Pong looks fine to me

  Suppose I've mixed up red and blue in the code that passes a color to C. Here's what I'd see if I tested only these two colors.

  #v(12pt)
  #colors(
    color-row([Black], 0, 0, 0),
    color-row([White], 255, 255, 255),
  )

  #question[Which color would you try next?]
]

#slide[
  = That's a funny shade of red #emoji.face.smile.sweat

  #big[`ClearBackground(red);`]

  #colors(
    color-row([Correct order], 255, 0, 0),
    color-row([Swapped bytes], 0, 0, 255),
  )

  We sent all four bytes, but the 255 ended up in the third one. That's where raylib looks for blue.
]

#slide[
  = What did the C function actually get?

  Even if the bytes are in order, we could still pass them in the wrong place. I'd like to call a small C function from Rocky and see what it gets.

  #v(8pt)
  #align(center)[
    #text(size: 27pt)[
      ```
      int red_value(Color color) {
          return color.r;
      }
      ```
    ]
  ]

  I'd expect `255` for pure red.

  #question[What other color on the previous slides would pass this test?]
]
