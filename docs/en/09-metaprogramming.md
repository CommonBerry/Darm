# Metaprogramming

Darm keeps metaprogramming deliberately small. There are no textual macros in
v0.1. The language provides three tools:

1. **Attributes** that configure items and drive built-in code generation.
2. **Compile-time evaluation** for constants and generated data.
3. **Compile-time reflection** over types and sizes.

A textual macro system is reserved for a future edition.

## Attributes

An attribute is written `#[...]` on the line before an item, field, parameter,
or match arm:

```darm
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Vec2:
    x: f32
    y: f32
```

Attributes may take arguments in parentheses. Arguments are literals,
identifiers, named arguments (`name: value`), or nested conditions such as
`not(...)`, `all(...)`, and `any(...)`:

```darm
#[deprecated(note: "use Vec2::length instead", since: "0.4")]
#[export(name: "engine_update")]
#[cfg(not(feature: "audio"))]
```

The compiler checks attribute placement and arguments (`E0210`). Unknown
attributes are an error in v0.1; an attribute cannot be silently ignored.

### Built-in attributes

| Attribute | Applies to | Effect |
| --- | --- | --- |
| `#[derive(...)]` | struct, enum | generates trait implementations |
| `#[test]` | function | marks a unit test |
| `#[export]` | function | exposes the function to the host |
| `#[persist]` | struct, enum, module binding | preserves state across hot reload |
| `#[repr(C)]` | struct, enum | C-compatible layout |
| `#[repr(transparent)]` | one-field struct | same layout as the field |
| `#[inline]` | function | inlining hint to the compiler |
| `#[deprecated(note, since)]` | any item | warning at use sites |
| `#[must_use]` | function, type | warning when the result is ignored |
| `#[cfg(...)]` | any item | conditional compilation |
| `#[doc(hidden)]` | any item | excludes the item from generated docs |
| `#[allow(lint)]` / `#[warn(lint)]` / `#[deny(lint)]` | item, module | adjusts lint levels |
| `#[on_reload]` | function | hook called after a hot reload |
| `#[migrate(from: N)]` | function | state migration hook (experimental) |

`#[export]` functions use the C-compatible subset of types described in
[Embedding](15-embedding.md#calling-script-functions).

## Derive

`#[derive]` generates implementations for a fixed set of traits:

| Derive | Generated behavior |
| --- | --- |
| `Debug` | `{:?}`-style structured output |
| `Clone` | field-by-field clone |
| `Copy` | bitwise copy; requires all fields `Copy` |
| `PartialEq` | field-by-field equality |
| `Eq` | marker for total equality |
| `PartialOrd` | lexicographic ordering |
| `Ord` | total ordering |
| `Hash` | consistent hashing of fields |
| `Default` | field defaults (`0`, `false`, `""`, `Vec::new()`, …) |

```darm
#[derive(Debug, Clone, PartialEq, Eq, Hash)]
pub enum Direction:
    North
    South
    East
    West
```

Rules:

- `Copy` requires `Clone`; the compiler adds it implicitly if missing and emits
  a note.
- `Eq` requires `PartialEq`; `Ord` requires `Eq` and `PartialOrd`.
- `Hash` and `Eq` must agree: equal values must hash equally.
- Derives are field-order sensitive for `PartialOrd`, `Ord`, and `Hash`.
- Deriving on an enum with fields is supported; `Default` requires exactly one
  unit variant marked `#[default]`:

```darm
#[derive(Default)]
pub enum Mode:
    #[default]
    Menu
    Playing
    Paused
```

User-defined derives are **Reserved**. `derive` is not a macro system; it cannot
be extended in v0.1.

## Compile-time evaluation

`comptime fn` declares a function that runs during compilation:

```darm
comptime fn fib(n: u64) -> u64:
    if n < 2:
        n
    else:
        fib(n - 1) + fib(n - 2)

const FIB_20: u64 = fib(20)
```

Rules:

- `comptime fn` functions are available only at compile time. They cannot be
  called at runtime and do not appear in the module's function table.
- They may call other `comptime fn` functions and use `const` values.
- They may not perform I/O, access capabilities, spawn actors, or read mutable
  global state.
- They must terminate within a compile-time budget (`E0211`) and may not
  allocate more than a fixed amount of memory.
- Panics during evaluation become compile errors with the panic message and the
  call stack.

A `const` item may use any expression whose value the compiler can evaluate,
including calls to `comptime fn`:

```darm
const TILE: usize = 32
const MAP_WIDTH: usize = 256
const MAP_TILES: usize = MAP_WIDTH * MAP_WIDTH

const SPAWN_TABLE: [Vec2; 4] = build_spawns()

comptime fn build_spawns() -> [Vec2; 4]:
    [
        Vec2 { x: 0.0, y: 0.0 },
        Vec2 { x: 64.0, y: 0.0 },
        Vec2 { x: 0.0, y: 64.0 },
        Vec2 { x: 64.0, y: 64.0 },
    ]
```

Compile-time evaluation is deterministic and happens per module, so the same
source always produces the same constants.

## Conditional compilation

`#[cfg]` removes items before type checking:

```darm
#[cfg(debug)]
pub fn draw_debug_overlay(stats: &Stats):
    // ...

#[cfg(feature: "audio")]
mod audio

#[cfg(not(feature: "audio"))]
fn play_audio(_sound: &Sound):
    // no-op
```

Conditions:

| Form | True when |
| --- | --- |
| `feature: "name"` | the feature is enabled |
| `debug` | debug profile is selected |
| `release` | release profile is selected |
| `not(cond)` | the condition is false |
| `all(a, b, ...)` | every condition is true |
| `any(a, b, ...)` | at least one condition is true |

Configuration is fixed at build time. There is no runtime reflection over
features.

## Reflection

Compile-time reflection is limited to a small set of intrinsics in
`core::mem` and `core::any`:

```darm
const size: usize = size_of::<Vec2>()
const align: usize = align_of::<Vec2>()
const name: str = type_name::<Vec2>()
```

- `size_of::<T>()` and `align_of::<T>()` are comptime constants.
- `type_name::<T>()` returns the fully qualified name as a `&'static str`.
- There is no runtime type inspection, no `Any` downcast, and no reflection over
  fields in v0.1.

Hosts that need field metadata use the generated documentation or the type
table in the bytecode module.

## Testing support

```darm
#[test]
fn parses_empty_input():
    let result = parse("")
    assert_eq(result, Ok(Ast::Empty))

#[test]
#[should_panic(expected: "overflow")]
fn rejects_overflow():
    checked_add(i64::MAX, 1).unwrap()
```

- `#[test]` functions take no parameters and return `()`.
- `#[should_panic]` inverts the test result; the optional `expected` argument
  must appear in the panic message.
- Tests are compiled only for the test profile and are excluded from release
  bytecode.
- Integration tests live in `tests/*.darm` and import the library package.

## What is not supported

The following are **Reserved** and rejected in v0.1:

- textual macros (`macro`, `quote`, `$`)
- procedural macros or compiler plugins
- user-defined derives
- build scripts that generate source
- runtime code generation or JIT-compiled user code

The design rationale: macros interact poorly with significant indentation and
make diagnostics harder to read. If a future edition adds them, they will be
hygienic, declaration-based, and indentation-aware.

## Checklist

- Prefer a function over an attribute when behavior can be expressed directly.
- Keep `comptime` evaluation small and deterministic.
- Put `#[cfg]` boundaries around whole modules or items, not inside expressions.
- Document every feature flag in the package documentation.
- Mark types that cross reload boundaries with `#[persist]` deliberately.
