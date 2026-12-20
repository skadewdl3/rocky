#import "@preview/touying:0.6.1": *
#import "@preview/metropolyst:0.1.0": *
#import "@preview/fletcher:0.5.8" as fletcher

#let repo = "https://github.com/skadewdl3/rocky"
#let source(file, body) = link(repo + "/blob/main/" + file, body)
#let title = [`x + 1`]
#let ink = rgb("#23373b")
#let teal = rgb("#00685e")
#let rust = rgb("#a4460c")
#let mint = rgb("#c6e9e1")
#let peach = rgb("#ffdbbb")
#let gray = rgb("#e0e5e7")

#set text(font: "Fira Sans", size: 22pt)
#set par(leading: 0.55em)
#show raw: set text(font: "Fira Mono", size: 1.02em)
#let note(body) = text(size: 18pt, fill: teal, weight: "medium", body)
#let question(body) = block(width: 100%, above: 26pt, align(center, text(size: 24pt, weight: "medium", fill: rust, body)))
#let big(body) = align(center, text(size: 36pt, weight: "medium", body))
#let rows(widths, ..cells) = table(
  columns: widths, stroke: (x, y) => if y > 0 { (top: .6pt + gray) },
  inset: (x: 5pt, y: 12pt), align: left + horizon, ..cells.pos(),
)

// The same eight positions stay on screen while their interpretation changes.
#let bits(high: none, total: none) = {
  let position(n) = text(size: 18pt, fill: if n == 0 {rust} else {ink},
    if high != none { if n == 0 {high} else {str(calc.pow(2, 7 - n))} } else {" "})
  align(center, grid(
    columns: (76pt,) * 8, column-gutter: 5pt, row-gutter: 12pt, align: center,
    ..range(8).map(n => text(size: 46pt, font: "Fira Mono", fill: if n == 0 {rust} else {teal})[1]),
    ..range(8).map(position),
  ))
  block(height: 50pt, width: 100%, if total != none { big(total) })
}

// The declaration and return trees share the same binary expression.
#let declaration-node(name, type: none, kind: [DECLARATION]) = table(
  columns: (auto, auto),
  align: left + horizon,
  inset: (x: 9pt, y: 5pt),
  stroke: none,
  table.cell(colspan: 2)[#text(size: 10pt, weight: "bold", fill: teal)[#kind]],
  [#text(size: 18pt)[#name]],
  if type != none { [#text(size: 15pt, fill: ink)[#type]] } else { [] },
)

#let sum-tree(parents, lhs, rhs) = {
  import fletcher: diagram, node, edge
  set text(size: 19pt)
  let depth = parents.len()
  let branch = range(depth).map(i => (
    node((0, i), parents.at(i), fill: if i == 0 { mint } else { gray }, corner-radius: 4pt),
    edge((0, i), (0, i + 1)),
  )).flatten()
  align(center, diagram(
    spacing: (0pt, 18pt), node-inset: 5pt, edge-stroke: 1.6pt + teal,
    ..branch,
    node((0, depth), [*+*], radius: 15pt, fill: peach),
    node((-0.5, depth + 1), lhs, radius: 16pt, fill: mint),
    node((0.5, depth + 1), rhs, radius: 16pt, fill: mint),
    edge((0, depth), (-0.5, depth + 1)),
    edge((0, depth), (0.5, depth + 1)),
  ))
}

// Each row shows the four bytes that the C function receives.
#let color-row(label, r, g, b) = (
  label, str(r), str(g), str(b), [255],
  table.cell(fill: rgb(r, g, b), stroke: 1pt + gray)[],
)
#let colors(..data) = table(
  columns: (1.65fr, 1fr, 1fr, 1fr, 1fr, 1.15fr),
  align: (left, center, center, center, center, center),
  inset: (y: 12pt, x: 5pt),
  stroke: (x, y) => if y > 0 { (top: .6pt + gray) },
  [], [*Red*], [*Green*], [*Blue*], [*Opacity*], [*Screen*],
  ..data.pos().flatten(),
)


#let chapter(n, name) = focus-slide[
  #link(repo + "/issues/" + str(n))[#text(size: 21pt, fill: mint)[Rocky issue \##n]]
  #v(12pt)
  #heading(level: 1, outlined: true, bookmarked: true, text(size: 36pt, weight: "bold", name))
]
