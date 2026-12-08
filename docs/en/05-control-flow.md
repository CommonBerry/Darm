# Control Flow

Control flow in Darm is expression-based. `if`, `match`, and blocks produce
values; loops produce values through `break`. There is no `switch`, no `goto`,
and no fallthrough.

## Blocks as expressions

A block is a colon followed by an indented sequence of statements. Its value is
the value of its final expression. If the final statement is not an expression,
or the block is empty, the value is `()`.

```darm
let area =
    let w = 3.0
    let h = 4.0
    w * h
```

A block used as a value must appear where a statement is allowed; it cannot be
placed inside `(` or `[`. Bind it to a name first.

## `if`, `elif`, `else`

```darm
fn sign(n: i32) -> i32:
    if n < 0:
        -1
    elif n > 0:
        1
    else:
        0
```

- Conditions MUST be `bool`.
- `elif` is a single keyword, not `else if`.
- Branches are blocks and may contain any number of statements.
- If the `if` is used as a value, all reachable branches must produce the same
  type. A branch that diverges (returns, breaks, or panics) is compatible with
  any type.
- An `if` without a final `else` has type `()`.
- Parentheses around the condition are optional and discouraged.

### `if let`

`if let` matches a pattern and runs the block only when it matches:

```darm
if let Some(value) = cache.get(key):
    println("cached:", value)
else:
    println("miss")
```

The `else` branch runs when the pattern does not match. Bindings introduced by
the pattern are visible only inside the `if` block.

## `while`

```darm
let mut n = 0
while n < 10:
    n += 1
```

`while` evaluates its condition before each iteration and has type `()`.

### `while let`

```darm
while let Some(job) = queue.pop():
    process(job)
```

The loop ends when the pattern stops matching. The condition is re-evaluated
after each iteration.

## `loop`

`loop` repeats until an explicit `break`:

```darm
let mut attempts = 0
let result = loop:
    attempts += 1
    if let Ok(value) = try_connect():
        break value
    if attempts >= 5:
        break Err(Timeout)
```

`break value` makes the `loop` expression evaluate to `value`. `break` without
a value produces `()`.

## Labels, `break`, and `continue`

Loops may be labeled with a lifetime-like name:

```darm
'rows: for row in grid:
    for cell in row:
        if cell.blocked:
            continue 'rows
        if cell.goal:
            break 'rows
```

- A label is written `'name:` immediately before `loop`, `while`, or `for`.
- `break 'label` exits the named loop.
- `continue 'label` starts the next iteration of the named loop.
- `break` and `continue` without a label apply to the innermost loop.
- Breaking out of a labeled `loop` may carry a value; `while` and `for` always
  produce `()`.
- A label that is not attached to an enclosing loop is an error (`E0611`).

## `for` and iterators

```darm
for item in items:
    println(item)

for i in 0..10:
    println(i)

for (index, value) in items.iter().enumerate():
    println(index, value)
```

The `for` loop desugars to an iterator protocol:

```darm
let mut iter = items.into_iter()
while let Some(item) = iter.next():
    // body
```

- `for x in collection` consumes the collection when it implements
  `IntoIterator` by value.
- `for x in &collection` iterates over shared references.
- `for x in &mut collection` iterates over exclusive references.
- Ranges `a..b` and `a..=b` are iterators over integers.
- The loop variable is a new binding per iteration; it may be destructured with
  any pattern.

The `Iterator` trait and adapters are defined in the
[Standard Library](13-standard-library.md#iter).

## `match`

`match` is the primary branching construct for sum types:

```darm
pub enum Event:
    Quit
    Key { code: u32, pressed: bool }
    Resize(width: u32, height: u32)

fn describe(event: Event) -> str:
    match event:
        Event::Quit => "quit"
        Event::Key { code: 27, .. } => "escape"
        Event::Key { code, pressed: true } => "key down"
        Event::Key { .. } => "key up"
        Event::Resize(w, h) if w == h =>
            if w > 1024:
                format("{}x{} large square", w, h)
            else:
                format("{}x{} small square", w, h)
        Event::Resize(w, h) => format("{}x{}", w, h)
```

### Arm syntax

```
pattern [ if guard ] => expression
pattern [ if guard ] =>
    block
```

- An inline arm has a single expression on the same line.
- An arm whose `=>` ends the line has an indented block.
- Arms are evaluated top to bottom; the first matching arm wins.
- Guards are ordinary `bool` expressions evaluated after the pattern matches.
  Bindings are in scope inside the guard.
- `match` is an expression. All arms must unify to one type.

### Patterns

| Pattern | Example | Matches |
| --- | --- | --- |
| Literal | `0`, `"ok"`, `'x'` | equality |
| Wildcard | `_` | anything, binds nothing |
| Binding | `n` | anything, binds it |
| Binding with pattern | `n @ 1..=9` | range and binds `n` |
| Tuple | `(a, b)` | tuple of matching arity |
| Array | `[a, b, c]` | array of exact length |
| Slice rest | `[first, .., last]` | slice with at least two elements |
| Enum variant | `Event::Quit` | that variant |
| Record variant | `Event::Key { code, .. }` | variant with fields |
| Tuple variant | `Event::Resize(w, h)` | positional variant |
| Struct | `Point { x: 0.0, y }` | struct with matching fields |
| Range | `1..=10`, `'a'..='z'` | value in range |
| Or-pattern | `1 \| 2 \| 3` | any alternative |
| Reference | `&value` | dereferences one layer |

Patterns are checked for exhaustiveness. Missing cases are an error (`E0610`)
and the diagnostic lists a missing example, similar to Rust:

```
error[E0610]: non-exhaustive `match`
  --> src/main.darm:8:5
   |
 8 |     match shape:
   |     ^^^^^ pattern `Shape::Rect` is not covered
   |
   = help: add `Shape::Rect { .. } => ...`
```

Unreachable arms are a warning (`W0201`).

### Match ergonomics

When the scrutinee is a reference, patterns match through the reference
automatically. `match &point:` with pattern `Point { x, y }` binds `x` and `y`
as references. No explicit `&` or `ref` is required; write `&` in a pattern only
when you need to control the binding mode explicitly.

## `return`

`return` exits the enclosing function:

```darm
fn find(items: &[Item], id: u32) -> Option<&Item>:
    for item in items:
        if item.id == id:
            return Some(item)
    None
```

Returning a value of the wrong type is `E0308`. A function with return type
`()` may use bare `return`.

## Divergence

An expression has type `!` when it never produces a value. `panic(...)`,
`return`, `break`, and `continue` are divergent in their context. A divergent
expression can be used anywhere, which lets `match` arms mix values and
failures:

```darm
let value = match maybe:
    Some(v) => v
    None => panic("missing value")
```

## Rules summary

- Only `bool` is accepted in conditions.
- `if`/`elif`/`else` and `match` are expressions.
- `for`, `while`, and `loop` are expressions of type `()` except for `loop`,
  which may yield a value through `break`.
- No fallthrough, no `switch`, no `goto`.
- All `match` expressions must be exhaustive.
- Labels attach to loops only, and must be used by an enclosing `break` or
  `continue`.
- Statements end at a newline unless a continuation rule applies (see
  [Lexical Structure](02-lexical-structure.md#continuation-lines)).
