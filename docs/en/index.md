# The Darm Language

**Status:** v0.1 design preview · **Edition:** 2026 · **License:** MIT

Darm is a small, statically typed language designed to be embedded in host
applications. It targets games and game engines first, but it makes no
assumption about the domain: any program that needs a safe, fast, sandboxed
scripting language can host Darm.

```darm
#[derive(Clone, Copy)]
pub struct Vec2:
    x: f32
    y: f32

impl Vec2:
    pub fn length(&self) -> f32:
        (self.x * self.x + self.y * self.y).sqrt()

fn main():
    let target = Vec2 { x: 3.0, y: 4.0 }
    println("distance =", target.length())
```

## Value proposition

- **Embeddable by design.** The reference runtime is a bytecode virtual machine
  with a small, stable C API. Hosts open a state, load modules, register native
  functions, and call into scripts without a build step.
- **Safe by construction.** Values have single owners, aliasing is checked at
  compile time, and there is no garbage collector, no implicit global state, and
  no `unsafe` code in v0.1.
- **Fast by design.** Static types, monomorphized generics, deterministic
  destruction, and a register-based VM keep the runtime predictable. Arena
  regions give game loops cheap per-frame allocation.
- **Game-shaped.** First-class actors with typed messages, hot reload as a
  design requirement, and frame-scoped regions are part of the language and
  runtime, not add-ons.

## Philosophy

Darm follows three rules, in priority order:

1. **Embeddable.** The host is in control. Every capability, limit, and thread
   is explicit.
2. **Safe.** A program that compiles does not corrupt memory, and a sandboxed
   program cannot escape its capabilities.
3. **Fast.** Cost is visible: allocation, copying, and blocking are all
   explicit in the source.

## Audience

- Game and engine developers who need a scripting layer that scales from
  gameplay prototypes to shipped builds.
- Tool and application developers who want a small embedded language with
  static guarantees.
- Language designers interested in a Rust-flavored type system with
  indentation-based syntax and a Lua-flavored embedding story.

## Design principles

- Statically typed with local type inference.
- Moderately verbose and explicit; no hidden control flow.
- Significant indentation, four spaces per level, no tabs.
- Rust-inspired keywords, types, ownership, traits, and error values.
- Lua-inspired execution model: a bytecode VM, per-state runtime, host-owned
  lifecycle.

## What Darm is not

- Not a garbage-collected scripting language. There is no implicit collector and
  no tracing GC.
- Not an exception-based language. Expected failures are `Result` values;
  panics are bugs or sandbox-level aborts.
- Not an async language in v0.1. Concurrency is built on actors and messages.
- Not a systems language. There are no raw pointers or user `unsafe` blocks;
  native code lives behind the host API.

## Language at a glance

| Property | Choice |
| --- | --- |
| Typing | Static, strong, inferred |
| Paradigms | Functional, procedural |
| Memory | Ownership and borrowing; arena regions |
| Execution | Bytecode VM, embedded through a C API |
| Concurrency | Actors, typed channels, `Send`/`Sync` |
| Errors | `Option`/`Result`, `?`, `panic`, `pcall` |
| Blocks | Significant indentation, 4 spaces |
| Modules | Rust-style `mod`/`use`, `Darm.toml` packages |
| Files | `.darm` source, `.dbm` bytecode |
| Encoding | UTF-8 |
| License | MIT |

## Document map

| If you want to... | Read |
| --- | --- |
| Understand the project's identity and design provenance | [Project Charter](00-project-charter.md) |
| Write your first program | [Getting Started](01-getting-started.md) |
| Understand the surface syntax | [Lexical Structure](02-lexical-structure.md) |
| Learn the type system | [Types](03-types.md) |
| Embed Darm in C or C++ | [Embedding](15-embedding.md) |
| Ship a game loop with hot reload | [Hot Reload](12-hot-reload.md) |
| Check exact grammar and opcodes | Appendices |

## Status of this documentation

This book is the **normative reference** for the Darm language as designed for
v0.1. It is written specification-first: the behavior described here is what
the compiler, VM, and tooling are expected to implement. Implementation status
is tracked separately and may lag behind the text.

Features carry one of these labels:

| Label | Meaning |
| --- | --- |
| **Stable** | Semantics are fixed for the current edition. |
| **Experimental** | May change or be removed in a minor release. |
| **Reserved** | Syntax is recognized but rejected until a future edition. |

Unless a section says otherwise, features are **Stable** for v0.1.

## Conventions

- Code blocks marked `darm` are valid Darm source; `c` blocks are C; `toml`
  blocks are manifests.
- Error codes such as `E0308` refer to the taxonomy in
  [Diagnostics](16-diagnostics-and-security.md#error-code-taxonomy).
- The words MUST, SHOULD, and MAY are used as defined in RFC 2119.
- “Host” means the native application embedding the runtime.

## Inspiration

Darm is inspired by two languages. The project specification uses the markers
`[rs_herd]` (Rust heritage) and `[la_herd]` (Lua heritage); this book uses the
shorter **[rs]** and **[la]**. The full per-area provenance table is in the
[Project Charter](00-project-charter.md#design-provenance):

- **[rs]** — behavior modeled on Rust: lexical surface, type system, ownership,
  traits, error values, concurrency traits.
- **[la]** — behavior modeled on Lua: embedding model, bytecode VM, host-owned
  runtime, `pcall`-style panic capture.

Where the two conflict, safety and embedding come first, and the text calls out
the decision explicitly.

Darm is licensed under the MIT license.
