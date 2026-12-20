#import "@preview/touying:0.6.1": *
#import "util.typ": *

// Each table column is one byte. The offsets stay fixed across layouts.
#let memory(..runs) = {
  let cells = ()
  for (size, label, color) in runs.pos() {
    cells.push(table.cell(colspan: size, fill: color, label))
  }
  table(
    columns: (1fr,) * 16, align: center + horizon,
    inset: (x: 0pt, y: 12pt), stroke: 1.2pt + white,
    ..range(16).map(i => text(size: 16pt, str(i))),
    ..cells,
  )
}
#let x = (4, [`x`], mint)
#let t = (1, [`tick`], peach)
#let gap = (3, [padding], gray)
#let frame = [`struct Frame { x: i32, tick: u8 };`]

#chapter(103, [Structs and arrays])

#slide[
  = An array of two frames, in Rocky and LLVM IR

  #grid(columns: (1fr, 1fr), gutter: 28pt, row-gutter: 38pt, align: top,
    [#note[Rocky struct]
    ```rust
    struct Frame {
        x: i32,
        tick: u8,
    };
    ```],
    [#note[LLVM IR struct]
    ```llvm
    %Frame = type { i32, i8 }
    ```],
    [#note[Rocky array]
    ```rust
    [Frame; 2]
    ```],
    [#note[LLVM IR array]
    ```llvm
    [2 x %Frame]
    ```],
  )
]

#slide[
  = Four bytes for `x`, one for `tick`

  #big[#frame]
  #memory(x, t, (11, [  ?  ], white))
  I've put the position and the counter for the first frame in our array, `[Frame; 2]`.

  #question[Where would you put the next `Frame`?]
]

#slide[
  = Let's try byte 5

  #big[#frame]
  #memory(x, t, x, t, (6, [], white))
  Let's say the array starts at an address divisible by 4. If our machine needs four-byte alignment for an `i32`, the second `x` is one byte out of place.

  #v(43pt)
]

#slide[
  = Three bytes of padding get us to byte 8

  #big[#frame]
  #memory(x, t, gap, x, t, gap)
  Now each `Frame` takes up eight bytes, so every `x` lands on a four-byte boundary.

  #question[What are those last three bytes doing there?]
]

#slide[
  = What if we put `tick` first?

  #big[`struct Frame { tick: u8, x: i32 };`]
  #memory(t, gap, x, t, gap, x)
  We've moved the padding between `tick` and `x`. The fields have new offsets, but we still need eight bytes per frame.

  #v(43pt)
]
