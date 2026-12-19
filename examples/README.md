# Rocky front end and Pong

Check the program with `rocky --dump-ast examples/pong.rocky`. A successful
check gives the next compiler pass an abstract syntax tree with types,
conversions, and declaration references. The runner will call the sample's
parameterless `main` after students add LLVM IR generation and execution.

## Language rules for the exercise

- `var name = expression;` takes its type from the expression. Both
  `var name: int = expression;` and `int name = expression;` check the result
  against an explicit type. Every variable needs an initializer.
- Functions can call functions declared later in the file. Variables become
  visible after their initializer. A declaration in a nested block can hide an
  outer name. Parameters and the function's outer block share a scope.
- Use signed 64-bit integers for `int` and double precision for `float`.
  `size_t` is unsigned and has the target's C `size_t` width. Use explicit
  casts for mixed operations with `size_t`. The checker inserts conversions
  from `int` to `float` for compatible numeric operations and value transfers.
- Conditions accept `bool`, `int`, and `size_t`. An integer is true when it is
  nonzero. The operators `!`, `&&`, and `||` take Boolean operands.
  When generating IR, evaluate the right operand of `&&` and `||` only when
  the left operand does not determine the result.
- A function with no return annotation has a void result. Use `return;` to
  exit that function early. For a function that returns a value, the checker
  treats a loop as a possible path to the next statement. Add a return after
  the loop if that path is possible.
- A string literal contains the bytes between the quotes. Backslashes are
  literal bytes. String equality compares those bytes. For a C string
  parameter, generate storage with a trailing zero byte.
- An `extern fn` declaration provides the signature of a host function.
  Rocky checks argument count and types. The runtime resolves the function
  name. A typed pointer can be passed, returned, or compared with a pointer
  of the same type. The exercise can use these pointers as opaque handles.

## Raylib calls

The ball and paddle logic is in [pong.rocky](pong.rocky). The small C adapter in
[pong_raylib.c](pong_raylib.c) calls raylib for input and drawing. It maps
Rocky's 64-bit coordinates to raylib's C `int` and passes raylib's `Color`
structure by value from C. The sample uses W and S for the left paddle and
the arrow keys for the right paddle.

Build the adapter with the same C compiler and target as the host. On a system
with raylib and `pkg-config`, run this command to compile the adapter.

```sh
cc $(pkg-config --cflags raylib) -c examples/pong_raylib.c -o pong_raylib.o
```

The execution exercise links the adapter into the host with the flags from
`pkg-config --libs raylib`. Register the sample's external function names with
LLVM ORC. Use the target C calling convention, including its Boolean return
rules for `WindowShouldClose`. Run the window loop on the host's main thread.
