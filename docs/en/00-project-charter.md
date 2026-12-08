# Project Charter

This chapter states what Darm is, why it exists, and where each part of its
design comes from. It is the orientation document for the rest of the book: the
numbered chapters define behavior, while this charter defines identity,
priorities, and provenance.

## Identity

| Property | Value |
| --- | --- |
| Name | Darm |
| Status | v0.1 design preview |
| Edition | 2026 |
| Encoding | UTF-8 |
| License | MIT |
| Source artifact | `.darm` |
| Bytecode artifact | `.dbm` |
| Host integration | C API |

## Vision

Darm is a fully embeddable programming language built for game development,
while remaining domain-agnostic. A host application should be able to add a
safe, fast, sandboxed scripting layer without adopting a garbage collector, a
global runtime, or a foreign concurrency model.

The language is designed to scale from gameplay prototypes to shipped builds:
the same source compiles to bytecode that the host can load, limit, and hot
reload while the game is running.

## Value proposition

- **Embeddable by design.** A bytecode VM with a small C API; the host owns the
  state, the limits, and the lifecycle.
- **Safe by construction.** Single ownership, checked aliasing, no garbage
  collector, no implicit global state, and no `unsafe` in v0.1.
- **Fast and predictable.** Static types, monomorphized generics, deterministic
  destruction, and a register-based VM.
- **Game-shaped.** Actors with typed messages, hot reload as a requirement, and
  frame-scoped arena regions are part of the language, not add-ons.

## Philosophy

Three rules, in priority order:

1. **Embeddable.** The host is in control. Every capability, limit, and thread
   is explicit.
2. **Safe.** A program that compiles does not corrupt memory, and a sandboxed
   program cannot escape its capabilities.
3. **Fast.** Cost is visible: allocation, copying, and blocking are explicit in
   the source.

## Audience and paradigms

- **Audience:** game and engine developers, tool and application developers who
  want a small embedded language, and language designers interested in a
  Rust-flavored type system with indentation-based syntax and a Lua-flavored
  embedding story.
- **Paradigms:** functional and procedural.
- **Typing:** static and strong, with local type inference.
- **Style:** moderately verbose and explicit; no hidden control flow.
- **Blocks:** significant indentation, four spaces per level.

## Design provenance

Darm inherits from two languages. The markers **[rs]** and **[la]** used
throughout this book mean:

- **[rs]** — behavior modeled on Rust: lexical surface, type system, ownership,
  traits, error values, concurrency traits.
- **[la]** — behavior modeled on Lua: embedding model, bytecode VM, host-owned
  runtime, `pcall`-style panic capture.

The table below records the heritage of each area. Where a row says *own*, the
design is specific to Darm and is defined by the linked chapter.

| Area | Heritage | Notes |
| --- | --- | --- |
| Keywords, syntax, identifiers, reserved words, literals, operators, precedence | [rs] | See [Lexical Structure](02-lexical-structure.md) and [Appendix B](appendix-b-keywords-and-operators.md). |
| Delimiters and block structure | own | Significant indentation, four spaces per level, spaces instead of tabs, and a four-space hanging indent inside delimiters. See [Lexical Structure](02-lexical-structure.md). |
| Primitive, compound, and advanced types; polymorphism | [rs] | See [Types and Type System](03-types.md). |
| Visibility, constants, mutability | [rs] | Module bindings are immutable; see [Modules and Packages](08-modules-and-packages.md). |
| Memory management | [rs] | Ownership and borrowing, extended with arena regions for frames. See [Memory Model](07-memory-model.md). |
| Stack and heap | [rs] | Values live on the stack or in actor-owned heap storage. |
| Error handling | [rs] | `Option`, `Result`, `?`, `panic`, and `pcall`. See [Error Handling](06-error-handling.md). |
| Concurrency and parallelism | [rs] | Traits and type safety applied to an actor model. See [Concurrency and Actors](11-concurrency.md). |
| Functions and closures | [rs] | See [Functions and Closures](04-functions-and-closures.md). |
| Control flow | [rs] | Indentation blocks and `elif`. See [Control Flow](05-control-flow.md). |
| Metaprogramming | [rs] | Attributes, `derive`, and `comptime`. See [Metaprogramming](09-metaprogramming.md). |
| Execution model | [la] | Bytecode VM, host-owned state, and a C API. See [Execution Model](10-execution-model.md) and [Embedding](15-embedding.md). |
| Standard library | [la] | A small core with host-provided native modules. See [Standard Library](13-standard-library.md). |
| Tooling | own | A single `darm` CLI, under active development. See [Tooling](14-tooling.md). |
| Diagnostics and security | own | Clear errors with context and suggestions, capabilities, and sandboxing. See [Diagnostics and Security](16-diagnostics-and-security.md). |
| Embedding and host lifecycle | [la] | `darm_open`/`darm_close`, per-state runtime. See [Embedding and C API](15-embedding.md). |

Where the two heritages conflict, **safety and embedding come first**, and the
text calls out the decision explicitly.

## Source of truth

- This book is the **normative reference** for the language, the runtime, and
  the documented tooling behavior.
- The numbered chapters define semantics; this charter defines identity and
  provenance and yields to them on matters of behavior.
- Features carry **Stable**, **Experimental**, or **Reserved** labels; the
  meaning of each label is defined in the [Introduction](index.md).
- Tooling and non-finalized features are marked **WIP** or **Experimental** and
  may change in a minor release.

## What Darm is not

- Not a garbage-collected scripting language: there is no implicit collector.
- Not an exception-based language: expected failures are `Result` values;
  panics are bugs or sandbox-level aborts.
- Not an async language in v0.1: concurrency is built on actors and messages.
- Not a systems language: there are no raw pointers or user `unsafe` blocks.

Darm is licensed under the MIT license.
