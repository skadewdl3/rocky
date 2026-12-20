# LLVM IR generation in Rocky

I've allowed an hour for this, or about 75 minutes if we get into the extra questions. The numbers below match the slide footers. You can give the whole talk without building Rocky or writing any code live.

## Slides 1-4 (0-6 min) / From cables to `x + 1`

**1.** Say I want to change the 1 in `x + 1` to a 2. How many of you would be willing to get up and move a cable every time you changed your mind about a number?

On the original ENIAC, changing a calculation could mean moving cables and setting switches. By 1948, the Manchester Baby could keep its instructions in memory alongside the data. A year later, you could give EDSAC symbols on paper tape and let its loader work out the machine instructions.

I've cheated a little with the spacing on that timeline. The last gap is eight years. By 1957, you could write `Y = X + 1` in Fortran and leave the choice of instructions to the compiler. That's the bit I'd like us to work on in Rocky.

**2.** Bear with me for a minute while I talk about cats. If I say "The dog follows the cat" instead, who gets to decide where we're going? I've used the same words and the same grammar, but now the cat's in charge.

Let's do that with `x = y;`. Start with `x` at 3 and `y` at 7. After the assignment, both are 7. Go back to 3 and 7 and try `y = x;` instead. Now both are 3. That's what we mean by semantics.

**3.** Which spaces can I delete without changing the program? I can squeeze `x + 1` down to `x+1` and do the same around `=`. But if I type `varnext`, I've lost my keyword and gained a rather odd variable name.

*If someone who worked on the lexer is here, ask how it decides when a name ends.*

**4.** The parser sees `=` and knows to look for an initial value. It gets all the way to the semicolon before the declaration ends. That's why the whole sum sits under `next` in the tree.

With or without those spaces around `+`, we get the same tree. Now, can anyone tell me what type `x` has just by looking at that line?

## Slides 5-7 (6-12 min) / From types to LLVM IR

**5.** Here's why I care about the type. If I ask you what five divided by two is, I'd expect a few of you to ask which kind of division I mean. Integer division drops the fractional part, so I get 2. With floating-point numbers I get 2.5, even though I used the same `/` both times.

**6.** Let's put our line back inside `tick`. Now we can see where `x` comes from. I gave it the type `u8`, so Rocky can work out the type of the sum and give `next` that same type.

What if I change just the return type of `tick` to `bool`? Have I somehow made `next` a boolean? Rocky has a fairly direct answer for me here.

`cannot return value (expected bool, got u8)`

**7.** Remember the little tree we just drew for `next`? Read this instruction from the `add` outwards. The `i8` tells us we're adding two 8-bit integers. The inputs are `%x` and `1`, and I've named the result `%next` so I can use it again.

Why go through another language? Suppose I want to run `tick` on both an x86-64 laptop and an Arm board. I can describe the addition the same way for both. LLVM can simplify the IR and then choose instructions for each processor.

For example, if I changed the 1 to a 0, what could LLVM do with the addition? It could use `%x` directly and drop the `add` altogether.

Let's see how that one instruction fits into a whole function. This time we'll add two parameters.

## Slides 8-10 (12-18 min) / Writing `add` in LLVM IR

**8.** I've kept the line breaks so you can match each token to the code above it. Find `add`, `a` and `b` in that first line. As far as the lexer is concerned, all three are identifiers. Which one's the function? That's a question for the parser. The `EOF` at the end just means we're out of input.

**9.** Follow `return` down to the `+`. If I change the return statement to `return b + a;`, how much of this tree do I have to redraw? I can swap the two leaves and leave the whole function signature alone.

**10.** On the left is the tree Rocky prints. On the right is one way we could translate it. The parameters become local values `%a` and `%b`. I called the result `%sum` so I could refer to it again in `ret`.

There's one detail I'd like you to look at before we move on. I went to the trouble of writing `u8` three times in that function. Can anyone find a single `u8` on the right?

*If there's time, ask what we'd have to change in the IR if we made all three Rocky types `i8`. With the same overflow rules, the addition could look exactly the same. Keep that question in mind for division.*

## Slides 11-14 (18-26 min) / [Scalar types, #86](https://github.com/skadewdl3/rocky/issues/86)

**11.** What number have I put up here?

*Give people a moment. If someone says 255, ask if anyone can make a case for a negative number. If you hear both answers, ask each person how they got theirs.*

**12-13.** I like this example because we can settle the whole argument by looking at one bit. The seven on the right add up to 127 either way. Count the one on the left as 128 and you get 255. Count it as -128 and you get -1.

**14.** Remember how we could use the same `add` instruction either way? Try that with division. Unsigned division gives us 127. Signed division rounds toward zero, so -1 divided by 2 gives us 0. If we threw away the Rocky type as soon as we saw LLVM's `i8`, how would we know which instruction to use?

*One more for anyone looking at #86.* My laptop has 64-bit pointers and I'm compiling for a machine with 32-bit pointers. How wide should `usize` be? The program will run on the second machine, so we use its pointer width, 32 bits.

## Slides 15-17 (26-36 min) / [Integer arithmetic, #98](https://github.com/skadewdl3/rocky/issues/98)

**15.** I'd love to replace this entire function body with `return true;`. Can anyone give me an input that might make me regret it?

*Let someone explain why it should always work before asking for the largest possible `u8`. If someone brings up integer promotion in C, point out that Rocky gives both operands and the sum the type `u8` here.*

**16.** You might wonder why the type checker let me do that. If I'd written 256 as a `u8` literal, it could have caught the mistake. But I wrote 1, and whoever called my function passed in 255. Both fit perfectly well until we add them.

If we let the sum wrap, we end up asking whether 0 is bigger than 255. If we trap on overflow, we never get to ask. Returning `true` would change the behavior in either case. The issue leaves that choice open.

**17.** These two results come from LLVM 22.1.6. Both versions compared the sum with `x` as unsigned integers. The only difference going in was three letters on the addition, `nuw`.

Look at the first row. Have we seen that -1 anywhere else today? It's our eight ones from slide 11. LLVM worked out that the only input we need to check for is 255. In the second row we've promised LLVM that the sum won't wrap, so even that check disappears.

*If we checked for 255 before the addition, could we use `nuw` on the other path?* Yes, because the sum fits for every input left on that path. Be careful here. If the sum does overflow, `nuw` gives us a poison value in LLVM IR. It won't insert a trap for us.

## Slides 18-22 (36-46 min) / [Structs and arrays, #103](https://github.com/skadewdl3/rocky/issues/103)

**18.** We've spent quite a while trying to fit one number into a byte. Let's give ourselves a whole array to work with. Can you spot where the length and the element type of `[Frame; 2]` end up in the IR?

**19.** I'll take care of the first frame. I've used four bytes for the position and one for the counter. Where do you want to start the second frame?

*Wait for an answer before mentioning alignment. Five is a perfectly reasonable guess with the information I've given so far.*

**20.** There's a detail I left out. Our array starts at an address divisible by four, and every `i32` needs to start at one too. Count across to the second `x`. We're at offset 5. What's the next offset that works?

**21.** If we leave three bytes after `tick`, the second frame starts at offset 8. But why have I left three more bytes at the very end? There's no third frame!

Think about how you'd find element `i` in a longer array. You'd multiply `i` by the size of a frame. That size includes the padding wherever the frame happens to be, even at the end. Two complete frames take 16 bytes, and another array could start right after them.

**22.** Maybe we can save some space by moving `tick` to the front. Try it and you'll see the gap move right along with it. We've changed the field offsets and saved a grand total of zero bytes.

*Layout assumptions for these diagrams.* We keep the fields in source order. The position and the struct need four-byte alignment, and the counter needs one-byte alignment. Clang lays out the equivalent ordinary C structs this way on x86-64 Linux. We still get to decide how Rocky lays out its own internal types.

*Could the person who said five bytes be right after all?* A packed layout could fit two frames into ten bytes if the language permits it. The generated code would have to handle the weaker alignment.

## Slides 23-26 (46-56 min) / [Calling C from Rocky, #104](https://github.com/skadewdl3/rocky/issues/104)

**23.** I picked Pong for a slightly unfair reason. Think about the two colors you see most of the time when you play it.

When we call `ClearBackground`, we pass one `Color` to raylib. The first three bytes give us red, green and blue. The fourth sets the opacity. I've used 255 throughout so everything is fully opaque.

**24.** Suppose I got red and blue the wrong way round. For black, I've swapped a zero with a zero. For white, I've swapped 255 with 255. I could sit here playing Pong all afternoon and those two colors would still look fine. What color would you try?

*Wait for suggestions. If someone picks green, ask them to work out the red and blue values for pure green.*

**25.** I asked for red and got a lovely blue background. Any color with different red and blue values would have caught me out. Green would have let me get away with it again.

**26.** Now suppose I show you a passing test. I sent pure red to this C function and got 255 back. Would you approve my PR?

I'd like someone to try white. That returns 255 too, because the function only reads the red byte. A size check wouldn't catch the swap either. We'd still have four bytes.

*Can we catch any swap of two fields with a single color?* Try 10, 40, 90 and 255. Since all four values differ, any swap will show up if the C function checks all four fields.

If you're working on #104, there's a reason we want a call to a real C function. Even with all the bytes in the right order in memory, Rocky could put the argument somewhere the C function won't look.

## Slide 27 (56-60 min) / Contributing to Rocky

The link opens the [issue list](https://github.com/skadewdl3/rocky/issues). If someone's already working on an issue you're interested in, ask what they've tried so far. You might be able to split the work or help review their PR.

Remember when I broke `main` in week one? I merged code that needed AST definitions we hadn't even written yet. That's why I check which other changes an issue depends on.

If you're unsure what the code should do, put a small example in the comments. Show us the input and what you think the result should be. It's much easier to spot where we disagree when we're all looking at the same few lines of code.

When you ask for a review, tell us what you'd like a second opinion on. "Does this test actually reproduce the bug?" is a good reason to open a draft PR.

## Sources for the presenter

- [Penn on ENIAC programming](https://penntoday.upenn.edu/2006-03-16/record/record-totally-wired) and [the University of Manchester on the Baby](https://www.manchester.ac.uk/about/news/how-a-70-year-old-baby-changed-the-face-of-modern-computing/)
- [Cambridge on EDSAC's initial orders](https://www.cl.cam.ac.uk/~ey204/TreasureTrail/edsacposter.pdf) and [IBM's history of Fortran](https://www.ibm.com/history/fortran)
- [Rocky source at the session revision](https://github.com/skadewdl3/rocky/tree/c6ecc79f284d121c9dd75bbffb52973c05d4ea4a) and [Pong](https://github.com/skadewdl3/rocky/blob/main/examples/pong.rocky)
- [LLVM integer addition](https://llvm.org/docs/LangRef.html#add-instruction), [integer comparison](https://llvm.org/docs/LangRef.html#icmp-instruction) and [data layout](https://llvm.org/docs/LangRef.html#data-layout)
- [raylib's Color and ClearBackground declarations](https://github.com/raysan5/raylib/blob/master/src/raylib.h)
