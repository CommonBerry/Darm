# Style Guide

Darm has one canonical style. `darm fmt` implements it, and code that does not
match is reformatted. This chapter explains the rules so you can write code that
is already formatted and review diffs that only change behavior.

## Files and lines

- Source files are UTF-8 with LF line endings.
- One statement per line.
- Maximum line width is 100 columns. The formatter may exceed it when breaking
  would hurt readability, but source should stay within it.
- Do not leave trailing whitespace.
- End every file with a single newline.

## Indentation

- One level is four spaces.
- Never use tabs.
- Indent the contents of a block by one level after the `:` line.
- Do not indent `elif` and `else`; align them with the matching `if`.

```darm
if condition:
    do_work()
elif other:
    do_other()
else:
    fallback()
```

## Blank lines

- One blank line between top-level items.
- One blank line between logical sections inside a long function.
- No blank line immediately after a block opener or before its final line.
- Two blank lines are allowed before a section comment but are not required.

```darm
use physics::Vec2

pub struct Body:
    position: Vec2
    velocity: Vec2

pub fn step(body: &mut Body, delta: f32):
    body.position += body.velocity * delta
```

## Wrapped expressions

When an expression does not fit on one line:

1. Break inside parentheses, brackets, or braces.
2. Align continuation lines with the opening delimiter, **or** use a hanging
   indent of four extra spaces.
3. Put the closing delimiter on its own line when the content is multi-line.
4. End every line except the last with a comma in comma-separated constructs.

```darm
let total = first_value
    + second_value
    + third_value

let config = Config {
    width: 1280,
    height: 720,
    fullscreen: false,
}

let names = [
    "ada",
    "grace",
    "katherine",
]
```

Chained method calls put the dot at the start of the continuation line:

```darm
let visible = entities
    .iter()
    .filter(|e| e.alive)
    .map(|e| e.position)
    .collect::<Vec<Vec2>>()
```

## Colons and delimiters

- No space before a colon in a type annotation or field: `value: i32`.
- One space after a colon.
- No space inside parentheses or brackets: `call(a, b)`, `items[0]`.
- One space inside braces for one-line literals: `Vec2 { x: 1.0, y: 2.0 }`.
- No parentheses around `if`/`while` conditions.
- No space before `(` in calls or declarations.

## Operators

- One space on both sides of binary operators and `=`.
- No space after unary operators: `-x`, `!flag`, `&value`.
- No space around `::`, `.`, or `?`.
- Write `a..b` without spaces in ranges; add spaces only if a bound is a complex
  expression.

```darm
let ok = count > 0 && !paused
let slice = &items[start..end]
```

## Item order

Within a module, use this order:

1. `//!` module documentation
2. `use` declarations
3. constants and type aliases
4. structs, enums, and traits
5. `impl` blocks
6. functions
7. tests

Within an `impl` block, put constructors first, then accessors, then mutating
methods, then trait implementations.

## Imports

Group imports in three blocks, separated by a blank line:

1. standard library
2. external packages
3. crate-local modules

Sort each block alphabetically. Group names from the same path:

```darm
use collections::BTreeMap
use io::fs
use sync::{channel, ActorHandle}

use darm_math::{Mat4, Vec2, Vec3}

use crate::physics::{Body, Collider}
use crate::render::Renderer
```

Avoid glob imports outside preludes. Never import a name only for its side
effects; modules initialize explicitly.

## Attributes and documentation

Attributes go one per line, immediately above the item. Documentation comments
go above attributes, except for `#[doc]` attributes which may come first.

```darm
/// Applies damage to the player.
///
/// Damage is clamped to zero. Negative values heal.
///
/// # Examples
///
/// ```darm
/// let mut player = Player::new(100)
/// player.damage(10)
/// assert_eq(player.health(), 90)
/// ```
#[must_use]
pub fn damage(&mut self, amount: i32) -> i32:
    self.health = (self.health - amount).clamp(0, self.max_health)
    self.health
```

Documentation rules:

- The first line is a one-sentence summary ending with a period.
- Add `# Examples` with a runnable block for public API.
- Add `# Errors` when the function returns `Result`.
- Add `# Panics` when the function can panic.
- Do not document private items that are obvious from their name.
- Keep examples up to date; doc tests run in CI.

## Naming

| Kind | Convention | Example |
| --- | --- | --- |
| Module | `snake_case` | `collision` |
| Function, method | `snake_case` verb phrase | `apply_damage` |
| Variable | `snake_case` noun phrase | `remaining_health` |
| Constant | `SCREAMING_SNAKE_CASE` | `MAX_PLAYERS` |
| Struct, enum, trait | `UpperCamelCase` | `CollisionShape` |
| Enum variant | `UpperCamelCase` | `Shape::Circle` |
| Type parameter | single capital | `T`, `K`, `V` |
| Lifetime | short lowercase | `'a`, `'frame` |
| Boolean | `is_`, `has_`, `can_` prefix | `is_alive` |
| Test | subject + condition | `damage_below_zero_clamps` |

Avoid abbreviations except for established ones (`id`, `hp`, `dx`). Do not
prefix types with their module name (`physics::Vec2`, not
`physics::PhysicsVec2`).

## Functions and parameters

- Prefer `&str` over `&String` and `&[T]` over `&Vec<T>`.
- Accept `impl Trait` for parameters when the concrete type does not matter.
- Return owned values when the caller needs to keep them; return references
  otherwise.
- Keep functions under about 40 lines. Extract helpers when a function has more
  than three responsibilities.
- Avoid boolean parameters; use a named enum or an options struct.

```darm
// good
pub fn find_nearest(position: Vec2, candidates: &[Vec2]) -> Option<usize>

// avoid
pub fn find(position: Vec2, candidates: &[Vec2], first_only: bool) -> Option<usize>
```

## Error style

- Return `Result` for expected failures.
- Use `panic` only for broken invariants.
- Do not `unwrap` in library code; use `expect` with a message that explains the
  invariant, or propagate with `?`.
- Add context with `map_err` at module boundaries.
- Name error enums after the subsystem: `LevelError`, not `Error`.

## Ownership style

- Borrow by default; move only when ownership changes.
- Clone explicitly and locally; avoid cloning entire collections per frame.
- Use regions for per-frame temporaries, not for long-lived data.
- Prefer `&mut self` methods when mutation is part of the operation.

## Actors and concurrency

- Name message enums after the command they represent: `Command`, `Event`,
  `Query`.
- Include a `Stop` variant or use `ActorHandle::stop`.
- Use bounded channels for producer/consumer paths.
- Do not hold locks across `recv`, `send`, or native calls.
- Document the message protocol in the enum's doc comment.

```darm
/// Commands accepted by the simulation actor.
pub enum Command:
    /// Advance the world by `delta` seconds.
    Step(f32)
    /// Snapshot the current state and reply.
    Capture(Sender<Snapshot>)
    /// Stop after the current command.
    Stop
```

## Tests

- One behavior per test.
- Name tests as `subject_condition_expectation`.
- Use `assert_eq` with meaningful values, not `assert(true)`.
- Keep tests next to the code they test, or in `tests/` for integration.
- Never depend on wall-clock time or randomness in tests; inject a clock and a
  seeded `Rng`.

## Formatting check

Run before every commit:

```console
$ darm fmt --check
$ darm check
$ darm test
```

`darm fmt --check` is part of the recommended CI pipeline and of
`darm publish`.
