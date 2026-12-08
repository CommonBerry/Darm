# Types and Type System

Darm is statically and strongly typed. Every expression has a type known at
compile time; there are no implicit numeric conversions and no runtime type
tests on ordinary values. Local type inference removes most annotations without
giving up static guarantees.

This chapter defines the built-in types, compound types, generics, traits, and
conversion rules. Memory semantics of references are in
[Memory Model](07-memory-model.md).

## Primitive types

### Boolean

| Type | Size | Values |
| --- | --- | --- |
| `bool` | 1 byte | `true`, `false` |

Conditions in `if` and `while` MUST have type `bool`. There is no truthiness.

### Integers

| Type | Size | Range |
| --- | --- | --- |
| `i8` | 1 byte | −128 to 127 |
| `i16` | 2 bytes | −32,768 to 32,767 |
| `i32` | 4 bytes | −2³¹ to 2³¹−1 |
| `i64` | 8 bytes | −2⁶³ to 2⁶³−1 |
| `i128` | 16 bytes | −2¹²⁷ to 2¹²⁷−1 |
| `isize` | pointer-sized | signed pointer-sized integer |
| `u8` | 1 byte | 0 to 255 |
| `u16` | 2 bytes | 0 to 65,535 |
| `u32` | 4 bytes | 0 to 2³²−1 |
| `u64` | 8 bytes | 0 to 2⁶⁴−1 |
| `u128` | 16 bytes | 0 to 2¹²⁸−1 |
| `usize` | pointer-sized | unsigned pointer-sized integer |

The default integer type is `i32`. Arithmetic overflow panics by default in
both debug and release builds; use `wrapping_add`, `checked_add`, or
`saturating_add` when wrapping is intended.

### Floating point

| Type | Size | Notes |
| --- | --- | --- |
| `f32` | 4 bytes | IEEE 754 binary32 |
| `f64` | 8 bytes | IEEE 754 binary64, default |

Floating-point types follow IEEE 754 for `+ - * /` and comparison. `NaN` is
never equal to any value, including itself; use `is_nan`. Integer-to-float and
float-to-integer conversions require `as` or a checked `TryFrom` conversion.

### Text

| Type | Meaning |
| --- | --- |
| `char` | one Unicode scalar value, 4 bytes, `'a'` |
| `str` | immutable UTF-8 text of known length, unsized |
| `String` | owned, growable UTF-8 text |

`str` is unsized, so it appears behind a reference or in a container:
`&str`, `Box<str>`, `Rc<str>`. A string literal has type `&'static str`.

### Unit and never

| Type | Meaning |
| --- | --- |
| `()` | the unit type; one value, also written `()` |
| `!` | the never type; an expression that does not return |

A block without a trailing expression has type `()`. Functions such as
`panic(msg: str) -> !` never return normally, so they can appear where any type
is expected.

## Compound types

### Tuples

```darm
let pair: (i32, str) = (1, "one")
let (n, label) = pair
let single: (f32,) = (1.0,)
```

A one-element tuple needs a trailing comma; `(f32)` is just `f32` in
parentheses. The unit `()` is the zero-element tuple. Tuple fields are accessed
with `.0`, `.1`, and so on.

### Arrays

```darm
let fixed: [i32; 4] = [1, 2, 3, 4]
let zeroed = [0u8; 64]          // 64 bytes, all zero
let first = fixed[0]
```

Arrays have a compile-time length that is part of the type. Indexing is bounds
checked and panics on an out-of-range index. The length expression must be a
compile-time constant.

### Slices

A slice `[T]` is an unsized view into a contiguous sequence. It is used behind
a reference:

```darm
fn sum(values: &[i32]) -> i32:
    let mut total = 0
    for v in values:
        total += v
    total

fn main():
    let data = [1, 2, 3, 4]
    println(sum(&data))
```

An array coerces to a slice behind a reference. Slicing syntax `&data[1..3]`
produces a slice covering the half-open range.

### References

| Type | Meaning |
| --- | --- |
| `&T` | shared (immutable) borrow |
| `&mut T` | exclusive (mutable) borrow |
| `&'a T` | borrow with explicit lifetime |

References never own their referent. Borrow checking rules are in
[Memory Model](07-memory-model.md#borrowing).

### Function and closure types

| Type | Meaning |
| --- | --- |
| `fn(A, B) -> R` | function pointer |
| `fn(A)` | function pointer returning `()` |
| `impl Fn(A) -> R` | an opaque closure or function value |
| `dyn Fn(A) -> R` | boxed or borrowed closure object |

Closures are discussed in [Functions and Closures](04-functions-and-closures.md#closures).

## Structs

A struct is a nominal record type. Fields are declared with indentation and
each field ends its own line:

```darm
/// A 2D vector.
pub struct Vec2:
    pub x: f32
    pub y: f32
    label: str
```

- Fields are private to the defining module unless marked `pub`.
- Construction uses a struct literal with braces:
  `Vec2 { x: 1.0, y: 2.0, label: "v" }`.
- Field init shorthand is allowed: `Vec2 { x, y, label }`.
- All fields must be initialized; there is no default field value.
- A struct with no fields is a *unit struct* and is written without a colon or
  block: `pub struct Marker`. It has exactly one value, also written `Marker`.
- Tuple structs (`struct Pair(i32, i32)`) are not supported in v0.1; use a
  record struct or a tuple type alias.

Struct definitions may appear inside functions; they are still nominal and
scoped to the block.

## Enums

An enum is a nominal sum type. Each variant is either unit-like, tuple-like, or
record-like:

```darm
pub enum Token:
    Word(str)
    Number(f64)
    Symbol { kind: SymbolKind, line: u32 }
    End

pub enum SymbolKind:
    Plus
    Minus
```

Pattern matching is exhaustive. Variants share the enum's namespace and are
accessed through it: `Token::End`, `Token::Word("hi")`.

## Option and Result

`Option<T>` and `Result<T, E>` are ordinary enums defined in the prelude:

```darm
pub enum Option<T>:
    Some(T)
    None

pub enum Result<T, E>:
    Ok(T)
    Err(E)
```

They are imported automatically in every module. Methods and `?` are described
in [Error Handling](06-error-handling.md).

## Generics

Generic parameters are declared in angle brackets and may have bounds:

```darm
pub struct Pair<A, B>:
    first: A
    second: B

pub fn larger<T: Ord>(a: T, b: T) -> T:
    if a > b:
        a
    else:
        b

pub fn show<T>(value: T) -> String
where
    T: Display:
    format("{}", value)
```

- Type parameters use `UpperCamelCase` single letters by convention.
- A bound is written `T: Trait + OtherTrait`.
- `where` clauses are optional and may span lines; one bound per line is
  preferred when there are several.
- Generic code is monomorphized: each concrete instantiation is compiled
  separately. This gives predictable performance and no runtime boxing.
- Type arguments at a call site are usually inferred. Use the turbofish form
  when inference needs help: `text.parse::<i32>()`.
- Generic parameters cannot have default types in v0.1.

A generic type must be `Sized` unless it appears behind `&`, `Box`, or another
indirection. `?Sized` bounds are not supported in v0.1.

## Traits

A trait declares shared behavior:

```darm
pub trait Shape:
    fn area(&self) -> f32
    fn perimeter(&self) -> f32:
        // default method body
        0.0

pub trait Named:
    const KIND: str
    type Key
    fn name(&self) -> str
```

Rules:

- A trait may declare required methods, provided (default) methods, associated
  constants, and associated types.
- Implementations use `impl Trait for Type:` and must provide all required
  items.
- Method calls resolve through inherent `impl` blocks first, then through
  traits in scope. If two traits provide the same method and both are in scope,
  the call is ambiguous (`E0504`); disambiguate with
  `Trait::method(&value)`.
- Traits are not imported implicitly; `use` the trait to call its methods.
- Blanket implementations are allowed:
  `impl<T: Display> Show for T:`.
- A trait is object-safe if none of its methods are generic, none take `self`
  by value, and none mention `Self` in return position except behind an
  indirection. Only object-safe traits can be used as `dyn Trait`.

### Auto traits

Two marker traits are implemented automatically:

| Trait | Meaning |
| --- | --- |
| `Send` | the value may be moved to another actor or thread |
| `Sync` | the value may be shared by reference across actors or threads |

`Rc<T>`, `RefCell<T>`, and region-backed values are `!Send`. `Arc<T>` is `Send`
when `T: Send + Sync`. Messages in channels require `T: Send`. See
[Concurrency](11-concurrency.md).

## Trait objects and `dyn`

```darm
fn total_area(shapes: &[Box<dyn Shape>]) -> f32:
    let mut total = 0.0
    for shape in shapes:
        total += shape.area()
    total
```

`dyn Trait` erases the concrete type and carries a vtable. Use it when a
heterogeneous collection is required; prefer generics for hot paths because
they monomorphize and inline.

`impl Trait` in return position names an opaque type without naming it:

```darm
fn make_adder(n: i32) -> impl Fn(i32) -> i32:
    |x| x + n
```

## Type aliases

```darm
type EntityId = u32
type Callback = fn(EntityId) -> bool
```

Aliases are transparent: they introduce no new type and no runtime cost.
Generic aliases are allowed: `type Matrix<T> = [[T; 4]; 4];`.

## Recursive types

A type may not contain itself directly, because that would be infinitely sized.
Use indirection:

```darm
pub enum List<T>:
    Cons { head: T, tail: Box<List<T>> }
    Nil

pub struct Node:
    value: i32
    children: Vec<Node>
```

`Box<T>`, `Vec<T>`, `Rc<T>`, and `Arc<T>` provide the required indirection.

## Type inference

- Bindings infer their type from the initializer. A `let` without an initializer
  requires an explicit type.
- Integer and float literals default to `i32` and `f64` when unconstrained.
- Inference does not cross function boundaries: a function's parameter and
  return types are always known from its signature.
- Empty collection literals need an annotation:
  `let v: Vec<i32> = Vec::new()`.
- Closures infer their parameter and return types from the expected type; if no
  expected type exists, annotate the parameters.
- `if`, `match`, and blocks unify their branch types. A branch of type `!`
  unifies with any type.

## Conversions and casts

Darm distinguishes three operations:

| Operation | Syntax | Semantics |
| --- | --- | --- |
| Coercion | implicit | lossless widening allowed by the compiler |
| Cast | `expr as Type` | explicit, may truncate or reinterpret numeric value |
| Conversion | `T::from`, `TryFrom`, `.parse()` | user-defined, checked where relevant |

Implicit coercions are limited to:

- `&mut T` → `&T`
- `[T; N]` → `[T]` behind a reference
- a function item → `fn(...)`
- a concrete type → `dyn Trait` behind `Box`, `Rc`, `Arc`, or a reference
- an array → `Vec<T>` in `Vec::from([...])`

There are **no** implicit numeric conversions: `1i32` does not become `i64`
without `as` or `Into`. Numeric casts follow these rules:

- Integer → integer: truncates to the destination width (checked variants are
  available in the standard library).
- Integer → float: may round.
- Float → integer: truncates toward zero and panics on out-of-range or `NaN`
  values in a checked cast; use `TryFrom` to handle the failure.
- `bool` → integer and integer → `bool` are not allowed.
- `char` → `u32` is allowed; `u32` → `char` must use `TryFrom<char>`.
- Casting between unrelated struct or enum types is not allowed.

## Layout and representation

By default, the memory layout of a type is unspecified; it may change between
compiler versions. Two attributes affect layout:

- `#[repr(C)]` on a struct or enum gives a C-compatible layout and stable field
  order. Required for values passed to native functions by pointer.
- `#[repr(transparent)]` declares a single-field wrapper with the same layout as
  its field.

`size_of::<T>()` and `align_of::<T>()` are compile-time intrinsics available in
`core::mem`.

## Visibility

Items are private to their module by default. `pub` exports an item to the
parent module, and `pub use` re-exports it. Partial visibility modifiers such
as `pub(crate)` are not part of v0.1. See
[Modules and Packages](08-modules-and-packages.md).
