# Getting Started

This chapter takes you from an empty directory to a running, tested, formatted
Darm project. It assumes no previous knowledge of Darm, but it assumes you have
written code in a statically typed language before.

> **Status.** The `darm` command-line tool is under active development. The
> syntax and semantics in this book are normative; tooling details marked
> **Experimental** may change.

## Install

Darm is distributed as a single command-line tool, `darm`, which contains the
compiler, the runtime, the formatter, and the package manager. Build
instructions are published with each release. Verify the installation:

```console
$ darm --version
darm 0.1.0
```

## Create a project

```console
$ darm new hello
$ cd hello
```

The generated layout is:

```text
hello/
├── Darm.toml
└── src/
    └── main.darm
```

`Darm.toml` is the package manifest:

```toml
[package]
name = "hello"
version = "0.1.0"
edition = "2026"
license = "MIT"

[profile.release]
overflow-checks = true
```

`src/main.darm` is the entry module. Replace its contents with:

```darm
fn main():
    println("Hello, Darm!")
```

Run it:

```console
$ darm run
Hello, Darm!
```

## How a program is structured

A Darm program is a tree of modules. The root module of a binary is
`src/main.darm` and must define `fn main`. A library root is `src/lib.darm` and
exposes `pub` items instead.

Execution order is:

1. The host opens a runtime state (the `darm` CLI does this for you).
2. Modules are compiled to bytecode and loaded in dependency order.
3. Module-level `let` bindings and `const` items are initialized.
4. `main` is called.

`main` may return `()` or a `Result`:

```darm
fn main() -> Result<(), Error>:
    let config = load_config()?
    run(config)
    Ok(())
```

When `main` returns `Err(e)`, the CLI prints the error and exits with a nonzero
status.

## Values and variables

Bindings are immutable by default and require `mut` to change:

```darm
fn main():
    let name = "Darm"        // type inferred: str
    let mut score: i32 = 0   // explicit type
    score += 10
    println(name, "score =", score)
```

Assignment moves ownership of heap values. Copying is always explicit with
`.clone()` unless the type implements `Copy`:

```darm
let a = String::from("hello")
let b = a.clone()        // explicit copy
let c = a                // move; `a` is no longer usable
```

## Functions and blocks

A function body is a block introduced by `:` and indented by four spaces. The
value of a block is the value of its final expression, so `return` is optional
at the end:

```darm
fn add(a: i32, b: i32) -> i32:
    a + b

fn main():
    let total = add(2, 3)
    println("total =", total)
```

## Conditionals and loops

```darm
fn classify(n: i32) -> str:
    if n < 0:
        "negative"
    elif n == 0:
        "zero"
    else:
        "positive"

fn main():
    for n in 1..=5:
        println(n, "is", classify(n))

    let mut n = 0
    while n < 3:
        n += 1
```

Conditions must be `bool`; Darm has no truthiness.

## Structs, enums, and methods

```darm
#[derive(Clone, Copy, Debug)]
pub struct Point:
    x: f32
    y: f32

#[derive(Clone, Copy, Debug)]
pub enum Shape:
    Circle { radius: f32 }
    Rect { width: f32, height: f32 }

impl Shape:
    pub fn area(&self) -> f32:
        match *self:
            Shape::Circle { radius } => 3.14159 * radius * radius
            Shape::Rect { width, height } => width * height

fn main():
    let shapes = [Shape::Circle { radius: 1.0 }, Shape::Rect { width: 3.0, height: 2.0 }]
    for shape in shapes:
        println("area =", shape.area())
```

`match` must be exhaustive. New enum variants therefore force you to revisit
every `match`.

## Errors

Expected failures are values. Use `Result`, `Option`, and the `?` operator:

```darm
use io::fs

fn read_score(path: &str) -> Result<i32, ParseError>:
    let text = fs::read_to_string(path)?
    let value = text.trim().parse::<i32>()?
    Ok(value)

fn main() -> Result<(), ParseError>:
    let score = read_score("score.txt")?
    println("score =", score)
    Ok(())
```

`?` returns early with the error, converting it through `From` when needed.
Panics are reserved for bugs and sandbox-level aborts; use `pcall` only at
boundaries where a panic must be contained.

## Modules

Every file is a module. Declare submodules so the compiler can find them:

```darm
// src/main.darm
mod physics
use physics::gravity

fn main():
    println("g =", gravity())
```

```darm
// src/physics.darm
pub fn gravity() -> f32:
    9.81
```

## Test, check, format

```darm
// src/lib.darm
pub fn add(a: i32, b: i32) -> i32:
    a + b

#[test]
fn addition_works():
    assert_eq(add(2, 3), 5)
```

```console
$ darm check      # type and ownership checks, no code generation
$ darm test       # run unit and integration tests
$ darm fmt        # format the project
$ darm fmt --check
```

## What to read next

- [Lexical Structure](02-lexical-structure.md) for the exact token and
  indentation rules.
- [Types](03-types.md) and [Memory Model](07-memory-model.md) before writing
  large programs.
- [Embedding](15-embedding.md) if you are integrating Darm into a native host.
- [Style Guide](17-style-guide.md) before contributing code to a shared
  codebase.
