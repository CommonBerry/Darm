# Appendix E: Glossary

Terms are listed alphabetically. Cross-references point to the chapter that
defines the concept in full.

**Actor** — an independent VM instance with its own heap, stack, and mailbox.
Actors communicate by moving messages through channels. See
[Concurrency](11-concurrency.md).

**Actor handle** — `ActorHandle<T>`, the owner-side reference to a running
actor. Provides `join`, `is_finished`, `stop`, and `id`.

**Arena / region** — a bump allocator that frees all allocations at once. Used
for per-frame scratch data. See [Memory Model](07-memory-model.md#arena-regions).

**Attribute** — compile-time metadata written `#[...]` above an item. See
[Metaprogramming](09-metaprogramming.md#attributes).

**Block** — the indented body of a function, branch, loop, or match arm.
Introduced by `:`.

**Borrow** — a temporary reference to an owned value, written `&T` or `&mut T`.
Borrows obey the aliasing-XOR-mutability rule.

**Bytecode** — the instruction stream produced by the compiler and executed by
the VM. Packaged as a `.dbm` module. See
[Appendix C](appendix-c-bytecode.md).

**Capability** — a named permission granted by the host, such as `fs.read` or
`time`. Scripts start with none. See
[Diagnostics and Security](16-diagnostics-and-security.md#security-model).

**`Copy`** — a trait for types that are duplicated implicitly instead of moved.
Requires all fields to be `Copy` and forbids `Drop`.

**`Clone`** — a trait for explicit duplication with `.clone()`. May allocate.

**Comptime** — execution during compilation. `comptime fn` functions run in the
compiler and cannot perform I/O. See
[Metaprogramming](09-metaprogramming.md#compile-time-evaluation).

**DEDENT** — the lexer token that closes an indentation block.

**Darm state** — the host-owned runtime object that contains modules, actors,
and resources. Created by `darm_open`, destroyed by `darm_close`.

**.dbm** — the Darm bytecode module file extension.

**Drop** — the trait that runs cleanup when a value is destroyed. Drop is
deterministic and runs in reverse declaration order.

**Edition** — a year-named language version such as `2026`. Edits semantics only
for packages that opt in. See
[Compatibility](appendix-d-compatibility.md#editions).

**Exhaustive match** — a `match` that covers every possible value of the
scrutinee. The compiler enforces exhaustiveness.

**Exported function** — a function marked `#[export]` and callable from the
host through the C API.

**Fingerprint** — a structural hash of a type or function signature, used to
check compatibility during module linking and hot reload.

**Fn / FnMut / FnOnce** — traits implemented by closures according to how they
capture values.

**Garbage collector** — none. Darm uses ownership, borrowing, and regions for
memory management.

**Global** — a module-level `let` binding or `const`. Initialized once, in
dependency order.

**Host** — the native application that embeds the Darm runtime.

**Hot reload** — replacing a module while the program runs, preserving
`#[persist]` state. See [Hot Reload](12-hot-reload.md).

**INDENT** — the lexer token that opens an indentation block.

**Indentation** — four spaces per level. Tabs are rejected. See
[Lexical Structure](02-lexical-structure.md#whitespace-and-indentation).

**Lifetime** — the region of code during which a borrow is valid, written `'a`.
Most lifetimes are inferred.

**Lint** — a named compiler check with a level (`allow`, `warn`, `deny`).

**Mailbox** — the queue behind a `Receiver<T>`. A closed mailbox makes `recv`
return `None`.

**Manifest** — `Darm.toml`, the package description and dependency list.

**Match arm** — one `pattern => body` branch of a `match`.

**Move** — transferring ownership of a value. The source binding becomes
unusable.

**Module** — a `.darm` file or an inline `mod` block. Declared with `mod` and
imported with `use`.

**Never type** — `!`, the type of expressions that do not return, such as
`panic`.

**NLL** — non-lexical lifetimes; borrows end at their last use rather than at
the end of a block.

**Package** — a directory with a `Darm.toml` manifest containing a library,
binaries, or both.

**Panic** — an unrecoverable failure that unwinds to a `pcall` boundary or the
host boundary. Reserved for bugs and aborts.

**`pcall`** — a function that runs a closure and converts a panic into
`Err(Panic)`.

**Prelude** — items imported automatically into every module.

**Profile** — a build configuration, `debug`, `release`, or `test`.

**`Receiver` / `Sender`** — the two ends of a typed channel.

**Reference** — `&T` or `&mut T`; a non-owning pointer with compile-time
guarantees.

**Region** — see *arena*.

**Result** — `Result<T, E>`, the standard type for expected failures.

**Safe point** — a position where an actor may be paused for scheduling or hot
reload: function call, loop back-edge, or blocking receive.

**`Send`** — a marker trait for values that may be moved to another actor or
thread.

**`Sync`** — a marker trait for values that may be shared by reference across
actors or threads.

**Span** — a source range attached to a diagnostic, with start and end
positions.

**`spawn`** — the keyword form that creates an actor: `spawn move:` followed by
a block.

**Stable** — a feature with fixed semantics for the current edition.

**Statement** — a `let` binding, an expression statement, or a nested item.

**`str` / `String`** — `str` is immutable UTF-8 text; `String` is its owned,
growable counterpart.

**Trait** — a set of methods and associated items that types implement.

**Trait object** — `dyn Trait`, a value that erases its concrete type and
carries a vtable.

**Unit `()`** — the type with exactly one value, used for functions that return
nothing.

**UTF-8** — the source encoding and string encoding. String indexing is by
bytes and must respect scalar-value boundaries.

**Value stack** — the per-actor stack that holds call frames and registers.

**VM** — the bytecode virtual machine that executes Darm modules.

**Whitespace** — spaces, newlines, and comments. Only indentation is
significant.

**Witness / `where` clause** — a trailing clause that states generic bounds:
`where T: Display`.

**Zero-sized type** — a type such as `()` or a unit struct that occupies no
bytes.
