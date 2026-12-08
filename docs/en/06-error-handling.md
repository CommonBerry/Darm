# Error Handling

Darm separates two kinds of failure:

- **Expected failures** are values: `Option<T>` and `Result<T, E>`. Callers
  must handle them.
- **Panics** are bugs, contract violations, or sandbox aborts. They unwind to
  the nearest `pcall` boundary or host call boundary.

There are no exceptions and no `try`/`catch` syntax.

## `Option<T>`

`Option` represents a value that may be absent:

```darm
pub enum Option<T>:
    Some(T)
    None
```

```darm
fn find_player(id: u32) -> Option<Player>:
    let index = index_of(id)?
    Some(players[index])
```

The `?` operator on an `Option` returns `None` from the enclosing function when
the value is `None`; otherwise it unwraps `Some(value)`. The enclosing function
must return `Option<U>`.

Common methods:

| Method | Result |
| --- | --- |
| `is_some()` / `is_none()` | `bool` |
| `unwrap()` | value, panics on `None` |
| `expect(msg)` | value, panics with `msg` on `None` |
| `unwrap_or(default)` | value or `default` |
| `unwrap_or_else(f)` | value or `f()` |
| `map(f)` | `Option<U>` |
| `and_then(f)` | `Option<U>` from `f(T) -> Option<U>` |
| `ok_or(err)` | `Result<T, E>` |
| `filter(pred)` | `Option<T>` |
| `take()` | replaces with `None` and returns the old value |
| `replace(value)` | stores `value`, returns the old value |

`unwrap` and `expect` are appropriate in prototypes, tests, and cases where the
invariant is locally obvious. They are discouraged in library code.

## `Result<T, E>`

`Result` represents success or a typed error:

```darm
pub enum Result<T, E>:
    Ok(T)
    Err(E)
```

```darm
use io::fs

pub enum ConfigError:
    ReadFailed(IoError)
    ParseFailed { line: u32, message: String }
    MissingField(str)

fn load_config(path: &str) -> Result<Config, ConfigError>:
    let text = fs::read_to_string(path)
        .map_err(ConfigError::ReadFailed)?
    let config = parse_config(text)?
    Ok(config)
```

### The `?` operator

`expr?` evaluates `expr`:

- If it is `Ok(value)`, the expression becomes `value`.
- If it is `Err(e)`, the enclosing function returns `Err(From::from(e))`.
- On `Option`, `None` returns early; `Some(v)` becomes `v`.

The enclosing function's return type must be a compatible `Result` or `Option`.
Conversions are performed with the `From` trait, so define
`impl From<InnerError> for OuterError` to make `?` ergonomic across layers.

`?` is not allowed in a function that returns neither `Result` nor `Option`
(`E0612`). It is also not allowed in a block that is not a function body, except
inside a closure, where it applies to the closure.

### Common methods

| Method | Result |
| --- | --- |
| `is_ok()` / `is_err()` | `bool` |
| `ok()` | `Option<T>` |
| `err()` | `Option<E>` |
| `unwrap()` / `expect(msg)` | value, panics on `Err` |
| `unwrap_or(default)` | value or `default` |
| `map(f)` | `Result<U, E>` |
| `map_err(f)` | `Result<T, F>` |
| `and_then(f)` | chains a fallible operation |
| `or_else(f)` | recovers with another `Result` |
| `ok_or` on `Option` | lifts an `Option` into a `Result` |

## Designing error types

Prefer a dedicated enum per module or subsystem. Enums make the set of failures
explicit and exhaustively matchable:

```darm
#[derive(Debug)]
pub enum LevelError:
    NotFound { path: String }
    InvalidSyntax { line: u32, column: u32 }
    UnsupportedVersion(u16)

impl Display for LevelError:
    fn fmt(&self, f: &mut Formatter) -> Result<(), FormatError>:
        match self:
            LevelError::NotFound { path } => write(f, "level not found: {}", path)
            LevelError::InvalidSyntax { line, column } =>
                write(f, "invalid syntax at {}:{}", line, column)
            LevelError::UnsupportedVersion(v) =>
                write(f, "unsupported level version {}", v)
```

The `Error` trait marks a type as a reportable error:

```darm
pub trait Error: Debug + Display:
    fn source(&self) -> Option<&dyn Error>:
        None
```

Use `Box<dyn Error>` when a boundary must accept arbitrary errors. Use concrete
enums everywhere else; they are cheaper and easier to match.

## Panics

A panic aborts the current computation in the current actor. It is not a
recoverable error value.

```darm
pub fn must_get(map: &Map<str, i32>, key: &str) -> i32:
    match map.get(key):
        Some(v) => v
        None => panic(format("missing key: {}", key))
```

Sources of panics:

- explicit `panic(message)`
- `assert(cond, message)`, `assert_eq(a, b)`, `assert_ne(a, b)`
- `unwrap()` / `expect()`
- out-of-bounds indexing
- integer overflow and division by zero
- stack overflow, allocation failure, or a host resource limit
- a panic that crosses an `#[export]` boundary is caught by the host first

Panic behavior:

1. Unwinding runs `Drop` for live values in the actor, in reverse declaration
   order.
2. The panic stops at the nearest `pcall` boundary, if any.
3. If no `pcall` catches it, it stops at the actor boundary. The actor's
   mailbox closes and `ActorHandle::join` returns `Err(panic)`.
4. If it crosses a host call, `darm_call` returns `DARM_PANIC` and the error is
   available through `darm_last_error`.

Panics never cross into native code as unwinding. The C API converts them to
status codes.

## `pcall`

`pcall` captures a panic and returns it as a value:

```darm
fn parse_user(text: &str) -> User:
    // may panic on malformed input
    User::from_json(text)

fn main():
    let result = pcall(|| parse_user(input))
    match result:
        Ok(user) => println("loaded", user.name)
        Err(p) =>
            eprintln("invalid save:", p.message)
            // recover: use defaults
```

Signature:

```darm
pub fn pcall<T>(f: impl FnOnce() -> T) -> Result<T, Panic>
```

`pcall` takes a closure because it needs a function boundary to unwind to. The
closure runs, and either its value becomes `Ok(value)` or the panic becomes
`Err(panic)`. Panics raised inside the closure's `Drop` implementations are not
recoverable and abort the actor.

Example with cleanup:

```darm
let load = ||:
    let file = File::open(path)
    process(file)

let result = pcall(load)
```

When the operation needs statements, bind the block closure to a name first, as
above. Block closures cannot appear inside call parentheses.

## `Panic`

```darm
pub struct Panic:
    pub message: String
    pub kind: PanicKind

pub enum PanicKind:
    Explicit
    Assertion
    Bounds
    Overflow
    OutOfMemory
    Cancelled
    Host
```

A `Panic` does not carry a runtime stack trace by default; the host can attach a
trace when reporting. Use the message for diagnostics and the kind for program
decisions.

`Panic` implements `Debug`, `Display`, and `Error`, so a `Result<T, Panic>`
returned by `join` or `pcall` can be propagated with `?` into a
`Result<T, Box<dyn Error>>` boundary.

## `pcall` versus `Result`

Use `Result` for failures that are part of the contract:

- file not found
- malformed input that the caller can report
- network or device errors
- validation failures

Use panics for failures that indicate a bug or an unrecoverable state:

- broken invariants
- out-of-bounds access caused by logic errors
- arithmetic overflow
- missing required host capabilities

Use `pcall` sparingly:

- at plugin or mod boundaries where untrusted code runs
- around user-defined callbacks invoked from a long-lived loop
- when converting a legacy panicking API into a `Result`

Do not use `pcall` as a substitute for designing errors. It loses type
information and hides control flow.

## Errors across boundaries

| Boundary | Behavior |
| --- | --- |
| Script call from script | `Result` values propagate normally; panics unwind |
| Script → host (`#[export]`) | panic is caught; `darm_call` returns `DARM_PANIC` |
| Host → script | host returns an error value or status; script sees it as an ordinary value or panic at the boundary |
| Actor → actor | a panic ends the actor; the handle reports it |
| Module reload | a panic during reload is reported; the old module stays live |

## Guidance

- Put `#[must_use]` on functions returning `Result` or `Option` when ignoring
  the result is always a bug.
- Use `map_err` to add context as errors cross module boundaries.
- Do not stringify errors early; keep them typed until they are displayed.
- Return `Result` from `main` for command-line tools.
- Reserve `panic` for code that cannot proceed safely.
