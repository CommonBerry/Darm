# Lexical Structure

This chapter defines how source text is turned into tokens. It covers source
files, whitespace and indentation, identifiers, keywords, literals, comments,
and punctuation. The full token-level grammar is in
[Appendix A](appendix-a-grammar.md).

## Source files

- A source file has the extension `.darm` and MUST be valid UTF-8.
- An initial byte-order mark (BOM) is accepted and ignored.
- Line endings may be LF or CRLF; the lexer normalizes CRLF to LF.
- Source text is otherwise taken verbatim; Darm does not perform Unicode
  normalization on the file as a whole.

## Whitespace and indentation

Darm uses significant indentation. A block is introduced by a colon (`:`) at
the end of a line and contains the following lines that are indented one level
deeper.

Rules:

1. **Indentation unit.** One level is exactly **four spaces**. Eight, twelve,
   and so on are valid deeper levels.
2. **Tabs are rejected.** A tab character in indentation is a lexical error
   (`E0003`). The formatter replaces tabs with spaces.
3. **Indentation must be uniform.** A line may be indented only to a level that
   was opened by a block. Returning to a level that was never open is a dedent
   error (`E0004`).
4. **Blank lines are ignored.** A line containing only whitespace or a comment
   does not affect indentation.
5. **A block must contain at least one statement.** An empty block is a parse
   error (`E0104`). Use `()` as the body of a stub function or an empty branch.

```darm
fn main():
    let x = 1          // level 1
    if x > 0:          // level 1
        println(x)     // level 2
    println("done")    // back to level 1
```

### Continuation lines

A newline normally terminates a statement. Newlines are **not** statement
terminators in these cases:

- Inside `(`, `[`, or `{`, where newlines are formatting only.
- When the last token on the line is a binary operator, an assignment operator,
  `,`, or `where`.
- When the next non-comment line begins with `.` or a binary operator.

```darm
let total = first
    + second
    + third

let names = [
    "ada",
    "grace",
]
```

Inside delimiters, alignment is free-form, but the [Style Guide](17-style-guide.md)
requires either alignment with the opening delimiter or a four-space hanging
indent. A block expression (a colon followed by an indented block) MUST NOT
appear inside `(` or `[`; bind it to a name first.

### Semicolons

Darm has no statement terminator. A `;` outside a string or comment is an
error (`E0008`). Write one statement per line.

## Identifiers

```ebnf
ident          = XID_Start { XID_Continue } | "_" { XID_Continue } ;
```

Identifiers use Unicode `XID_Start`/`XID_Continue` characters with two
restrictions: the ASCII underscore `_` is allowed, and a lone `_` is a pattern
wildcard, not an identifier. Non-ASCII identifiers are accepted but the style
guide recommends ASCII for portability.

The compiler normalizes identifiers to NFC before comparison. Two identifiers
that differ only by normalization compare equal.

### Naming conventions

| Kind | Convention | Example |
| --- | --- | --- |
| Module, function, variable, field | `snake_case` | `load_level`, `max_speed` |
| Type, trait, enum, variant | `UpperCamelCase` | `PlayerState`, `Shape` |
| Constant, static | `SCREAMING_SNAKE_CASE` | `MAX_ENTITIES` |
| Type parameter | single uppercase letter | `T`, `U`, `K`, `V` |
| Lifetime | short lowercase name | `'a`, `'frame` |

Conventions are enforced by lint (`W0101`), not by the parser.

## Keywords

The following words are reserved and cannot be used as identifiers.

### Declaration and item keywords

`const`, `enum`, `fn`, `impl`, `let`, `mod`, `pub`, `struct`, `trait`, `type`,
`use`

### Control-flow keywords

`break`, `continue`, `elif`, `else`, `for`, `if`, `in`, `loop`, `match`,
`return`, `while`

### Modifier and marker keywords

`as`, `dyn`, `move`, `mut`, `self`, `Self`, `spawn`, `where`

### Value keywords

`true`, `false`

### Path keywords

`crate`, `super`

### Reserved for future use

The following words are recognized as reserved. Using one is an error
(`E0002`) that explains the reserved status.

`async`, `await`, `become`, `box`, `do`, `macro`, `override`, `priv`, `try`,
`unsafe`, `virtual`, `yield`

`pass` is **not** a keyword and is not needed: an empty block is rejected.

## Literals

### Boolean literals

`true` and `false`, of type `bool`.

### Integer literals

```ebnf
int_lit        = dec_lit | hex_lit | oct_lit | bin_lit ;
dec_lit        = digit { digit | "_" } [ int_suffix ] ;
hex_lit        = "0x" hex_digit { hex_digit | "_" } [ int_suffix ] ;
oct_lit        = "0o" oct_digit { oct_digit | "_" } [ int_suffix ] ;
bin_lit        = "0b" bin_digit { bin_digit | "_" } [ int_suffix ] ;
int_suffix     = "i8" | "i16" | "i32" | "i64" | "i128" | "isize"
               | "u8" | "u16" | "u32" | "u64" | "u128" | "usize" ;
```

Examples:

```darm
let a = 42
let b = 1_000_000
let c = 0xFF_FF
let d = 0o755
let e = 0b1010_0110
let f = 1u8
let g = 9_000_000_000i64
```

Underscores may appear between digits but not at the start or end, and not
twice in a row (`E0005`). An unsuffixed integer literal has type `i32` unless
inference determines a different integer type. A literal that does not fit its
type is an error (`E0304`); `0xFFFFFFFF` is `i32` by default and therefore an
error unless the context selects `u32` or a suffix is used.

### Floating-point literals

```ebnf
float_lit      = digit { digit | "_" } "." digit { digit | "_" } [ exponent ] [ float_suffix ]
               | digit { digit | "_" } exponent [ float_suffix ] ;
exponent       = ( "e" | "E" ) [ "+" | "-" ] digit { digit } ;
float_suffix   = "f32" | "f64" ;
```

A floating-point literal requires a digit after the decimal point; `1.` is not
a float. `.5` is not a float either. Use `1.0` or `0.5`. Without a suffix, a
float literal has type `f64`.

```darm
let a = 3.14159
let b = 1e9
let c = 6.022_140_76e23
let d = 1.5f32
```

### Character literals

A character literal is a single Unicode scalar value in single quotes:

```darm
let a = 'a'
let nl = '\n'
let emoji = '\u{1F600}'
```

A character literal must contain exactly one scalar value (`E0006`).
`'\u{...}'` accepts one to six hexadecimal digits.

### String literals

A string literal is UTF-8 text in double quotes. It may not contain a literal
newline; use `\n` or a raw string.

```darm
let name = "Darm"
let quoted = "she said \"hi\""
let path = "C:\\games\\darm"
```

Escape sequences:

| Escape | Meaning |
| --- | --- |
| `\n` | line feed |
| `\r` | carriage return |
| `\t` | horizontal tab |
| `\\` | backslash |
| `\"` | double quote |
| `\'` | single quote |
| `\0` | null |
| `\u{1F600}` | Unicode scalar value |

An unknown escape is an error (`E0007`). A lone surrogate or a value above
`U+10FFFF` in `\u{...}` is an error (`E0006`).

Raw strings ignore escapes and may span lines:

```darm
let pattern = r"\d+"
let json = r#"{ "name": "Darm" }"#
```

A raw string is introduced by `r"` or `r#*"` and closed by `"` followed by the
same number of `#`. Newlines inside a raw string are preserved exactly,
including leading and trailing newlines.

String literals have type `&'static str`. They are stored in the module
constant pool and are immutable.

### Byte strings (reserved)

`b"..."` byte strings are **Reserved** for v0.2 and rejected in v0.1.

## Comments

| Form | Purpose |
| --- | --- |
| `// text` | line comment, runs to end of line |
| `/// text` | documentation comment for the following item |
| `//! text` | documentation comment for the enclosing module |
| `/* text */` | block comment, may nest |

```darm
//! Arithmetic helpers.
//! This comment documents the module.

/// Adds two numbers.
///
/// # Examples
///
/// ```darm
/// assert_eq(add(2, 3), 5)
/// ```
pub fn add(a: i32, b: i32) -> i32:
    a + b
```

Block comments nest, so `/* a /* b */ c */` is one comment. An unterminated
block comment is `E0009`. `///` and `//!` comments are collected by the
compiler and rendered by `darm doc`.

## Operators and punctuation

The lexer produces the following multi-character tokens:

`::`, `->`, `=>`, `==`, `!=`, `<=`, `>=`, `&&`, `||`, `<<`, `>>`, `+=`, `-=`,
`*=`, `/=`, `%=`, `&=`, `|=`, `^=`, `<<=`, `>>=`, `..`, `..=`, `#[`.
A closure's parameter list uses two `|` tokens; `||` in prefix position is an
empty parameter list, while in infix position it is logical OR.

Single-character tokens are `(`, `)`, `[`, `]`, `{`, `}`, `,`, `:`, `.`, `+`,
`-`, `*`, `/`, `%`, `&`, `|`, `^`, `!`, `~`, `<`, `>`, `=`, `@`, `?`, `_`,
`'`.

`~` is reserved and rejected by the parser; use `!` for bitwise NOT.

Whitespace is never allowed inside a multi-character token. `> =` is two
tokens, not `>=`.

Precedence, associativity, and the meaning of each operator are listed in
[Appendix B](appendix-b-keywords-and-operators.md#operator-precedence).

## Tokenization summary

| Token class | Produced from |
| --- | --- |
| `NEWLINE` | end of a logical line |
| `INDENT` / `DEDENT` | indentation change managed by the lexer |
| `IDENT` | identifier |
| `INTEGER`, `FLOAT`, `CHAR`, `STRING` | literals |
| keywords | reserved words above |
| punctuation | operator table above |
| `EOF` | end of file |

The lexer inserts `INDENT` and `DEDENT` tokens so the parser can consume blocks
without brace matching. A file with unbalanced indentation reports `E0004` with
both positions: the block opener and the offending line.
