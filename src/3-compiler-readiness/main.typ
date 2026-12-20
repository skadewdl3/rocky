#import "@preview/touying:0.6.1": *
#import "@preview/metropolyst:0.1.0": *
#import "util.typ": *

#show: metropolyst-theme.with(
  config-info(
    title: [LLVM IR generation in Rocky],
    author: [Soham Karandikar],
    date: datetime(year: 2026, month: 12, day: 20),
  ),
  font: "Fira Sans", header-size: 24pt, header-weight: "medium",
  hyperlink-color: teal, footer-size: 13pt, footer-progress: true,
)
#set smartquote(enabled: false)

#title-slide()

#include "intro.typ"
#include "issue-86.typ"
#include "issue-98.typ"
#include "issue-103.typ"
#include "issue-104.typ"

#slide[
  = Contributing to Rocky

  When you find an #link(repo + "/issues")[open issue] you'd like to work on, leave a comment so we know who's working on what.

  #v(10pt)
  Check whether anything needs to land first. If the description leaves you guessing, ask in the comments. I may have left out something important.

  #v(10pt)
  You can open a draft PR as soon as you have something you'd like us to look at. Even a failing test gives us something concrete to discuss.
]

#metadata((
  title: "5 - Recap and LLVM IR Code Generation",
  description: "I quickly recap the stages of frontend compiler development, then we go through examples of how to think about converting ASTs to LLVM IR. At the end, we discuss which issues to pick up and how to solve them.",
  date: "2026-12-20",
  video: "https://youtu.be/UnWEDxm32OE",
))<docs-config>
