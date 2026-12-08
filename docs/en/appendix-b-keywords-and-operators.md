# Appendix B: Keywords and Operators

This appendix is a quick reference. The normative definitions are in
[Lexical Structure](02-lexical-structure.md) and
[Appendix A](appendix-a-grammar.md).

## Keywords

### Items and declarations

| Keyword | Used in |
| --- | --- |
| `const` | constant item |
| `enum` | enum declaration |
| `fn` | function declaration and function pointer type |
| `impl` | inherent or trait implementation |
| `let` | binding statement |
| `mod` | module declaration |
| `pub` | visibility |
| `struct` | struct declaration |
| `trait` | trait declaration |
| `type` | type alias |
| `use` | import |

### Control flow

| Keyword | Used in |
| --- | --- |
| `break` | exit a loop, optionally with a value |
| `continue` | next iteration |
| `elif` | else-if branch |
| `else` | fallback branch |
| `for` | iteration |
| `if` | conditional |
| `in` | separates pattern and iterator |
| `loop` | infinite loop |
| `match` | pattern matching |
| `return` | early return |
| `while` | conditional loop |

### Modifiers and markers

| Keyword | Meaning |
| --- | --- |
| `as` | cast, import alias, package alias |
| `dyn` | dynamic trait object |
| `move` | capture by value in a closure |
| `mut` | mutable binding or reference |
| `self` | receiver value |
| `Self` | the implementing type |
| `spawn` | create an actor |
| `where` | generic bounds clause |

### Values and paths

| Keyword | Meaning |
| --- | --- |
| `true`, `false` | boolean literals |
| `crate` | package root path |
| `super` | parent module path |

### Reserved

`async`, `await`, `become`, `box`, `do`, `macro`, `override`, `priv`, `try`,
`unsafe`, `virtual`, `yield`.

Using a reserved word is `E0002`. Reserved words are kept out of the identifier
namespace so future editions can introduce them without breaking code.

## Punctuation

| Token | Meaning |
| --- | --- |
| `:` | block opener, type annotation, path separator in labels |
| `::` | path separator |
| `->` | return type |
| `=>` | match arm |
| `.` | field access, method call, tuple index |
| `..` / `..=` | range, rest pattern |
| `#[...]` | attribute |
| `?` | error propagation |
| `@` | binding with pattern |
| `_` | wildcard pattern |
| `'name` | lifetime or loop label |
| `!` | logical not, bitwise not on integers |
| `~` | reserved punctuation (bitwise not alternative); rejected |

## Operator precedence

Highest binds tightest. All binary operators are left-associative unless noted.

| Level | Operators | Associativity |
| --- | --- | --- |
| 1 | paths, calls `()`, indexing `[]`, field `.`, `?` | left |
| 2 | unary `-`, `!`, `&`, `&mut`, `*` | right |
| 3 | `as` | left |
| 4 | `*`, `/`, `%` | left |
| 5 | `+`, `-` | left |
| 6 | `<<`, `>>` | left |
| 7 | `&` | left |
| 8 | `^` | left |
| 9 | `\|` | left |
| 10 | `==`, `!=`, `<`, `<=`, `>`, `>=` | none (non-chaining) |
| 11 | `&&` | left |
| 12 | `\|\|` | left |
| 13 | `..`, `..=` | none |
| 14 | `=`, `+=`, `-=`, `*=`, `/=`, `%=`, `&=`, `\|=`, `^=`, `<<=`, `>>=` | right |

Notes:

- Comparison operators do not chain. `a < b < c` is a parse error; write
  `a < b && b < c`.
- `as` binds tighter than arithmetic: `x as f64 * 2.0` is `(x as f64) * 2.0`.
- `&mut` is a single borrow operator; `& mut` is not valid.
- Range operators cannot be chained: `0..10..20` is an error.
- Assignment is an expression only in statement position and produces `()`.

## Literal forms

| Form | Type | Example |
| --- | --- | --- |
| decimal | `i32` by default | `42`, `1_000` |
| hexadecimal | integer | `0xFF`, `0xDEAD_BEEF` |
| octal | integer | `0o755` |
| binary | integer | `0b1010_0110` |
| suffixed integer | named type | `1u8`, `9i64`, `1usize` |
| float | `f64` by default | `3.14`, `1e9`, `1.5f32` |
| boolean | `bool` | `true`, `false` |
| character | `char` | `'a'`, `'\n'`, `'\u{1F600}'` |
| string | `&'static str` | `"text"` |
| raw string | `&'static str` | `r"\d+"`, `r#"..."#` |

## Numeric suffixes

Integers: `i8`, `i16`, `i32`, `i64`, `i128`, `isize`, `u8`, `u16`, `u32`,
`u64`, `u128`, `usize`.

Floats: `f32`, `f64`.

## Built-in names

These are not keywords but are predeclared in the prelude:

`Option`, `Some`, `None`, `Result`, `Ok`, `Err`, `Vec`, `Map`, `Set`, `String`,
`Box`, `Rc`, `Arc`, `panic`, `assert`, `assert_eq`, `assert_ne`, `print`,
`println`, `eprint`, `eprintln`, `format`, `size_of`, `align_of`, `type_name`,
`Send`, `Sync`, `Sized`.

Shadowing a predeclared name is allowed with `let` but is discouraged at module
scope.
