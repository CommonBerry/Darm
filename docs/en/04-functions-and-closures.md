# Functions and Closures

Functions are the primary unit of behavior. Darm has free functions, methods,
associated functions, function pointers, and closures. All of them share one
call syntax and one set of calling conventions inside the VM.

## Function declarations

```ebnf
fn_decl        = [ "pub" ] "fn" IDENT [ generics ] "(" [ param_list ] ")"
                 [ "->" type ] [ where_clause ] block ;
```

```darm
pub fn distance(ax: f32, ay: f32, bx: f32, by: f32) -> f32:
    let dx = ax - bx
    let dy = ay - by
    (dx * dx + dy * dy).sqrt()
```

- The body is a block: a colon, a newline, and indented statements.
- The return type is optional. Without `->`, the function returns `()`.
- Parameters are separated by commas; a trailing comma is allowed.
- A parameter may be rebound as mutable with `mut name: Type`.
- Parameters are immutable by default.
- Darm has no default arguments and no overloading. Use distinct names, an
  options struct, or generics instead.
- Functions are items and may be declared at module scope or inside a block.
  Nested functions do not capture their environment; use a closure for that.

### Block value and `return`

A block evaluates to the value of its final expression. A trailing `return` is
therefore unnecessary but allowed:

```darm
fn absolute(n: i32) -> i32:
    if n < 0:
        -n
    else:
        n
```

`return expr` exits the function immediately with `expr`. `return` without an
expression is valid only when the return type is `()`.

Every reachable path must produce a value of the declared return type
(`E0601`). The compiler performs this check on `if`/`match` expressions and on
the final expression of the block.

### `main`

A binary's root module must define `main`. Two signatures are accepted:

```darm
fn main():
    // ...

fn main() -> Result<(), MyError>:
    // ...
    Ok(())
```

The runtime calls `main` after module initialization. When `main` returns
`Err(e)`, the CLI prints `e` using `Display` and exits with status 1. Panics are
reported with a diagnostic and a nonzero status.

Additional startup hooks are host-defined, not language-defined: a game host
typically calls exported functions from its own loop instead of `main`.

## Methods and associated functions

Methods are declared in an `impl` block. The first parameter determines the
receiver:

| Receiver | Meaning |
| --- | --- |
| `self` | takes ownership |
| `&self` | borrows immutably |
| `&mut self` | borrows mutably |
| *no receiver* | associated function, called as `Type::name(...)` |

```darm
#[derive(Clone, Copy)]
pub struct Rect:
    width: f32
    height: f32

impl Rect:
    pub fn new(width: f32, height: f32) -> Rect:
        Rect { width, height }

    pub fn area(&self) -> f32:
        self.width * self.height

    pub fn scale(&mut self, factor: f32):
        self.width *= factor
        self.height *= factor

    pub fn unit() -> Rect:
        Rect { width: 1.0, height: 1.0 }
```

Call syntax auto-borrows the receiver:

```darm
let mut r = Rect::new(2.0, 3.0)
r.scale(2.0)          // takes &mut self
let a = r.area()      // takes &self
let u = Rect::unit()  // associated function
```

`Self` names the implementing type inside an `impl` block. In `impl Trait for
Type`, `Self` is `Type`.

Multiple `impl` blocks for the same type are allowed, but inherent methods may
not be duplicated (`E0501`).

## Generics

```darm
pub fn first<T>(items: &[T]) -> Option<&T>:
    if items.is_empty():
        None
    else:
        Some(&items[0])

pub fn clamp<T: Ord>(value: T, low: T, high: T) -> T:
    if value < low:
        low
    elif value > high:
        high
    else:
        value
```

Bounds may be written inline or in a `where` clause:

```darm
pub fn print_all<T>(items: &[T])
where
    T: Display:
    for item in items:
        println(item)
```

Generic functions are monomorphized per instantiation. Compile time grows with
the number of instantiations, not with the number of calls.

## Function pointers

A function item is a zero-sized value that coerces to a function pointer when
needed:

```darm
fn double(n: i32) -> i32:
    n * 2

fn apply(f: fn(i32) -> i32, value: i32) -> i32:
    f(value)

fn main():
    let f: fn(i32) -> i32 = double
    println(apply(f, 21))
```

Function pointers cannot capture state. Use `impl Fn` or `dyn Fn` when closure
state is required.

## Closures

A closure is an anonymous function that captures values from its environment.

### Syntax

An expression closure is written with pipes and a single expression:

```darm
let double = |n: i32| n * 2
let add = |a: i32, b: i32| a + b
let no_args = || 42
```

A block closure is written with pipes, a colon, and an indented block:

```darm
let clamp_and_double = |n: i32| -> i32:
    let clamped = n.clamp(0, 100)
    clamped * 2
```

A closure with no parameters uses an empty pipe pair. In expression position it
is written `|| expr`; in block position it is written `||:` followed by the
indented body:

```darm
let answer = || 42
let load = ||:
    let text = fs::read_to_string("save.dat")?
    parse_save(text)
```

Block closures cannot appear inside `(` or `[`; bind them to a name first:

```darm
let compare = |a: &Item, b: &Item| -> Ordering:
    a.priority.cmp(b.priority)
items.sort_by(compare)
```

Return type annotations are optional. Parameter types may be omitted when the
expected type determines them.

### Capture modes

By default a closure captures by shared borrow, and by exclusive borrow when the
body mutates the captured value:

```darm
let count = 0
let read = || count + 1        // captures &count

let mut total = 0
let add = |n: i32|:
    total += n                 // captures &mut total
```

`move` forces the closure to take ownership of everything it captures:

```darm
let name = String::from("player")
let greet = move || println("hello", name)
```

After the `move`, the original binding is no longer usable. `move` is required
when a closure outlives its defining scope, including every closure passed to
`spawn`.

### The `Fn` traits

Closures implement up to three traits depending on how they use captures:

| Trait | Callable | Meaning |
| --- | --- | --- |
| `Fn` | any number of times | captures by shared reference |
| `FnMut` | any number of times | captures by exclusive reference |
| `FnOnce` | once | consumes a captured value |

Use these traits as bounds for higher-order functions:

```darm
pub fn map_twice<T, U>(value: T, f: impl Fn(T) -> U) -> U:
    f(f(value))

pub fn consume_once<F: FnOnce() -> i32>(f: F) -> i32:
    f()
```

A closure that only reads its captures implements all three traits; a closure
that moves a captured value out implements only `FnOnce`.

### Returning closures

Use `impl Trait` to return a closure without naming its type:

```darm
fn adder(n: i32) -> impl Fn(i32) -> i32:
    move |x| x + n
```

The returned closure must be `move` when it captures a local value. To store
different closure implementations in one variable, use `Box<dyn Fn(...)>`:

```darm
let mut handlers: Vec<Box<dyn Fn(i32) -> i32>> = Vec::new()
handlers.push(Box::new(|x| x + 1))
handlers.push(Box::new(|x| x * 2))
```

## Higher-order functions and iterators

Closures are most often used with iterator adapters:

```darm
let values = [1, 2, 3, 4, 5]
let even_squares = values
    .iter()
    .filter(|v| v % 2 == 0)
    .map(|v| v * v)
    .collect::<Vec<i32>>()
```

Iterator machinery is described in the
[Standard Library](13-standard-library.md#iter).

## Recursion

```darm
pub fn factorial(n: u64) -> u64:
    if n <= 1:
        1
    else:
        n * factorial(n - 1)
```

Darm does not guarantee tail-call optimization. Deep recursion consumes VM call
frames and eventually triggers a call-depth error (`E0702`); the host sets the
limit. Rewrite hot recursive code as loops or explicit stacks.

## Exported functions

A function exposed to the host is marked with `#[export]`:

```darm
#[export(name: "game_update")]
pub fn update(delta: f32):
    // `simulate` is defined in this module and receives the state it needs.
    simulate(delta)
```

`#[export]` functions must use host-compatible parameter and return types:
primitives, `str`, `String`, and `#[repr(C)]` structs. Exported functions are
listed in the module's export table and are callable through the C API. See
[Embedding](15-embedding.md#calling-script-functions).

## Variadic intrinsics

A small number of built-ins accept any number of arguments:
`print`, `println`, `eprint`, `eprintln`, and `format`. They are compiler
intrinsics, not user-declared variadic functions. Every argument is formatted
with `Display`, and `println` separates arguments with a single space:

```darm
println("hp =", hp, "of", max_hp)
let label = format("{} / {}", hp, max_hp)
```

User code cannot declare variadic functions in v0.1. Accept a slice
(`&[T]`) or a vector when variable arity is needed.

## Calling conventions inside the VM

- Arguments are evaluated left to right.
- Arguments are passed by value; a move occurs unless the type is `Copy`.
- `&T` and `&mut T` arguments are references and do not move the referent.
- Each call creates a VM call frame. The host controls the maximum depth.
- Panics unwind to the nearest `pcall` boundary or to the host call boundary.
- Native functions registered by the host are called through the same syntax
  and appear as ordinary module functions.
