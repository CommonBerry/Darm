# Modules and Packages

Darm organizes code in modules and distributes it in packages. The module
system is modeled on Rust: files are modules, `mod` declares children, and
`use` imports names. Packages are described by `Darm.toml`.

## Modules

### File modules

Every `.darm` file is a module. A module declared with `mod` is loaded from a
matching path:

| Declaration | Looked up at |
| --- | --- |
| `mod physics` in `src/main.darm` | `src/physics.darm` or `src/physics/mod.darm` |
| `mod physics` in `src/game.darm` | `src/game/physics.darm` or `src/game/physics/mod.darm` |

If both `physics.darm` and `physics/mod.darm` exist, the compiler reports an
ambiguity (`E0205`).

```darm
// src/main.darm
mod physics
mod renderer

fn main():
    physics::step(1.0 / 60.0)
    renderer::draw()
```

```darm
// src/physics.darm
pub fn step(delta: f32):
    // ...
```

A child module is **not** declared implicitly by the existence of a file. The
parent must contain a `mod` declaration, so the module tree is always visible in
source.

### Inline modules

`mod` may open a block instead of referring to a file:

```darm
pub mod config:
    pub const MAX_PLAYERS: u32 = 8
    pub const TICK_RATE: u32 = 60

fn main():
    println("max players:", config::MAX_PLAYERS)
```

Inline modules are useful for small helpers and for tests near their subject.

### The module tree

The root of a binary is `main.darm`; the root of a library is `lib.darm`. The
root module is named `crate`. Paths resolve as follows:

| Path | Meaning |
| --- | --- |
| `crate::physics::step` | from the package root |
| `super::helper` | from the parent module |
| `self::helper` | from the current module |
| `physics::step` | a child module, or an imported name |
| `darm_math::Vec2` | an external package |

`self` at the start of a path refers to the current module and is usually
omitted.

### Module initialization

- Modules are compiled and initialized in dependency order.
- A module's `let` bindings and `const` items run once, before any function in
  that module is called.
- Initialization is deterministic: dependencies first, then declaration order
  within a module.
- Initialization cycles are an error (`E0206`). Function-level recursion across
  modules is allowed.

Top-level `let` bindings must be immutable; `let mut` at module scope is an
error (`E0212`). Module bindings are initialized once per state and are
read-only afterward. Because actors may read them from different threads, a
module-level binding whose type is not `Sync` is rejected (`E0902`). For mutable
application state, use an actor, a `Mutex<T>` handle, or pass state explicitly.

## Visibility

- Items are private to their module by default.
- `pub` makes an item visible to the parent module and, when re-exported,
  outside the package.
- `pub` on a struct field makes the field accessible outside the module that
  defines the struct. Non-`pub` fields can still be constructed by the defining
  module only.
- Enum variants inherit the visibility of the enum.
- A module declared `pub mod` is visible to its parent; `mod` alone keeps the
  module private.

There is no partial visibility (`pub(crate)`, `pub(super)`) in v0.1.

```darm
pub struct Player:
    pub name: String
    score: i32           // private field

impl Player:
    pub fn score(&self) -> i32:
        self.score
```

## `use`

`use` brings names into scope:

```darm
use physics::Vec2
use physics::{Body, Collider}
use physics::collision as collide
use crate::config::MAX_PLAYERS
use darm_math::prelude::*
```

Rules:

- `use` paths are absolute from the crate root unless they start with `self`,
  `super`, or `crate`.
- Braces group several names from one path.
- `as` renames an import.
- A glob (`*`) imports all public names. Globs are allowed but discouraged in
  application code because they make origins unclear.
- `pub use` re-exports, which is how a library builds a public prelude.
- Duplicate imports of the same name are an error (`E0207`); shadowing an item
  with `let` is allowed.
- Imports are scoped to the module and do not leak into child modules.

A typical library layout:

```darm
// src/lib.darm
pub mod vec
pub mod matrix
pub mod prelude:
    pub use crate::vec::Vec2
    pub use crate::matrix::Mat4
```

## Packages

A package is a directory with a `Darm.toml` manifest. A package may contain one
library and any number of binaries.

### Manifest

```toml
[package]
name = "my-game"
version = "0.1.0"
edition = "2026"
authors = ["Ada <ada@example.com>"]
license = "MIT"
description = "A small arena shooter."
repository = "https://example.com/my-game"

[dependencies]
darm-math = "0.3"
darm-json = { version = "0.2", features = ["serde"] }
local-util = { path = "../local-util" }
pinned-lib = { git = "https://example.com/pinned-lib", rev = "9f2c1a" }

[dev-dependencies]
darm-testkit = "0.1"

[features]
default = ["audio"]
audio = []
debug-tools = ["darm-math/debug"]

[lib]
path = "src/lib.darm"

[[bin]]
name = "game"
path = "src/main.darm"

[profile.release]
overflow-checks = true
debug-assertions = false
```

Fields:

| Table | Purpose |
| --- | --- |
| `[package]` | name, version, edition, license, metadata |
| `[dependencies]` | runtime dependencies |
| `[dev-dependencies]` | test-only dependencies |
| `[features]` | compile-time feature flags |
| `[lib]` | library root path |
| `[[bin]]` | binary targets and their entry modules |
| `[profile.*]` | build settings for `debug` and `release` |

The package name is lowercase kebab-case and becomes the import name, with
hyphens converted to underscores: `darm-math` is imported as `darm_math`.

### Default layout

```text
my-game/
├── Darm.toml
├── Darm.lock
├── src/
│   ├── lib.darm
│   ├── main.darm
│   └── bin/
│       └── tools.darm
└── tests/
    └── integration.darm
```

- `src/lib.darm` is the library root, with package name `my_game`.
- `src/main.darm` is the default binary.
- `src/bin/*.darm` are additional binaries, named after their file.
- `tests/*.darm` are integration test crates that depend on the library.

### Dependencies and the lockfile

- Version requirements use semantic versioning: `"1.2"` means `>=1.2.0, <2.0.0`.
- `path` dependencies are resolved locally and take precedence.
- `git` dependencies must pin `rev`, `tag`, or `branch`; `rev` is recommended.
- `Darm.lock` records exact versions and content hashes. Commit it for
  applications; libraries may omit it.
- `darm build --locked` fails if the lockfile would change. `--frozen` also
  forbids network access.

Dependency resolution rules:

- The highest version satisfying all requirements is selected.
- Two packages that need incompatible major versions of the same dependency can
  coexist only if they never exchange those types across their public API;
  otherwise the compiler reports a type mismatch.
- Features are additive and unified across the graph. A feature must never
  change public API semantics in a way that breaks another dependent.
- Cycles between packages are an error (`E0208`).

### Entry points

| Target | Entry |
| --- | --- |
| Binary | `fn main` in the target's root module |
| Library | exported `pub` items; no `main` required |
| Embedded module | any module with `#[export]` functions |

A binary may also be a library plus a thin `main` that calls into it, which is
the recommended structure for games.

### Precompiled modules

For engines that ship game logic, the compiler can emit `.dbm` bytecode:

```console
$ darm build --release --emit bytecode
```

The output is placed in `target/darm/release/`. A `Darm.toml` dependency can
point to a precompiled package; the host loads it with `darm_load_bytecode`.
Bytecode is versioned: a `.dbm` built for a different format version is rejected
with `E0209`.

## Publishing

```console
$ darm add darm-math
$ darm remove darm-math
$ darm update
$ darm tree
$ darm vendor
$ darm publish
```

- `darm publish` validates the manifest, runs tests and `darm fmt --check`, and
  uploads an immutable version.
- Published versions cannot be overwritten or deleted.
- `darm vendor` copies dependencies into `vendor/` for offline builds.
- The registry is content-addressed; `Darm.lock` pins hashes.

## Features and conditional compilation

Features are compile-time booleans declared in the manifest:

```darm
#[cfg(feature: "audio")]
pub fn play(sound: &Sound):
    // ...

#[cfg(not(feature: "audio"))]
pub fn play(_sound: &Sound):
    // no-op build
```

`#[cfg]` is resolved before type checking. An item removed by `#[cfg]` does not
exist for the compiler, so references to it become unresolved-name errors.
Feature-gated public API must be documented as such.

See [Metaprogramming](09-metaprogramming.md#conditional-compilation) for the
full attribute syntax.

## Summary

- Files are modules; `mod` declares children; `use` imports names.
- Visibility is `pub` or private, with `pub use` for re-exports.
- Packages are declared in `Darm.toml` and locked in `Darm.lock`.
- Module initialization is deterministic and acyclic.
- Feature flags and precompiled `.dbm` modules support engine deployment.
