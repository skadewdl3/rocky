# Rocky front end and Pong

Check the program with `rocky --dump-ast examples/pong.rocky`. A successful
check gives the next compiler pass an abstract syntax tree with types,
conversions, and declaration references. The runner will call the sample's
parameterless `main` after students add LLVM IR generation and execution.

## Language rules for the exercise

- `var name = expression;` takes its type from the expression. Both
  `var name: i32 = expression;` and `i32 name = expression;` check the result
  against an explicit type. Every variable needs an initializer.
- Functions can call functions declared later in the file. Variables become
  visible after their initializer. A declaration in a nested block can hide an
  outer name. Parameters and the function's outer block share a scope.
- Signed integer types are `i8`, `i16`, `i32`, and `i64`. Unsigned
  integer types are `u8`, `u16`, `u32`, and `u64`. The number gives the
  width in bits. Floating-point types are IEEE 754 `f32` and `f64`.
- A whole-number literal takes its integer type from a declaration, call
  parameter, return type, cast, or typed operand when one is available. A
  decimal or exponent literal takes a floating-point type the same way.
  The defaults are `i32` and `f64`. The checker reports literals outside
  the selected type's range.
- Conversions between integer widths are implicit when both types have
  the same signedness and the destination is wider. The checker also
  widens `f32` to `f64` and converts integers to a floating-point type
  when that type can represent every value of the source type. Use a cast
  such as `u32(value)` for a change of signedness or a narrowing conversion.
- Conditions accept `bool` and all integer types. An integer is true when
  it is nonzero. The operators `!`, `&&`, and `||` take Boolean operands.
  When generating IR, evaluate the right operand of `&&` and `||` only
  when the left operand does not determine the result.
- A function with no return annotation has a void result. Use `return;` to
  exit that function early. For a function that returns a value, the checker
  treats a loop as a possible path to the next statement. Add a return after
  the loop if that path is possible.
- A string literal contains the bytes between the quotes. Backslashes are
  literal bytes. String equality compares those bytes. For a C string
  parameter, generate storage with a trailing zero byte.
- An `extern fn` declaration provides the signature of a host function.
  Rocky checks argument count and types. The runtime resolves the function
  name. An `extern struct` records C field order and types. It accepts
  numeric and Boolean fields, pointers, fixed-size arrays of C field
  types, and other external structures. Declare C array parameters using
  their explicit pointer types. Rocky rejects arrays by value in an
  `extern fn` signature.

## Structs, arrays, and pointers

```rocky
struct Ball { x: i32, trail: [i32; 4] };

fn move() {
    var ball = Ball { x: 40, trail: [0, 0, 0, 0] };
    var trail: [i32; 4]* = &ball.trail;
    var first: i32* = &(*trail)[0];
    *first = ball.x;
}
```

- Use `struct` for a Rocky structure and `extern struct` for a C layout.
  Both use named fields and support the same construction and field
  access syntax. A literal must initialize every field exactly once.
  Structures cannot contain themselves by value. A typed pointer can
  refer to the same structure type.
- `[T; N]` is a fixed-size array. `N` is a positive decimal integer
  literal. Use `var name: [T; N]` for an explicit array type on a
  declaration. Array literals must have compatible elements and an
  explicit length must match the element count.
- An array is a value with its own element type and length. It never
  converts implicitly to a pointer. Write `&array[0]` for a pointer to
  the first element or `&array` for a pointer to the whole array.
- Field access and indexing bind tighter than prefix operators. Use
  `(*pointer).field` or `(*pointer_to_array)[i]`. Indices are zero based.
  The checker rejects out-of-bounds literal indices. LLVM code generation
  must check dynamic indices and trap if an index is out of bounds.
- `&` requires storage such as a variable, a field of a variable, an
  array element, or a dereference. `*` accepts a pointer. The referenced
  storage must remain valid while the pointer is in use. Rocky does not
  check pointer lifetimes.
- Pointer arithmetic and direct pointer indexing are invalid. A compound
  assignment such as `array[f()] += 1` evaluates its target once.

## Raylib calls

[Pong](pong.rocky) calls raylib for input and drawing. It declares
raylib's `Color` as an `extern struct` with four `u8` fields in C field order.
`GetColor` returns the structure by value. `ClearBackground` and
`DrawRectangle` take it by value. W and S control the left paddle. The arrow
keys control the right paddle.

Type checking records which declaration each name refers to and keeps
the field order. Values of two different structure types are incompatible even
when their fields match. Calls can produce these values. Use `var value: Name`
to give a variable an explicit structure type.

For the execution exercise, resolve the names in the raylib library with
LLVM ORC and use the target C calling convention. The ABI specifies
how each target passes and returns structures by value and returns Boolean
values. Use C `int` and `unsigned int` widths of 32 bits for the sample.
Run the window loop on the host's main thread.
