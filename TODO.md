# TODO.md — Darm Roadmap (Zero to Beta)

**Structure:** Phases → Actions (checkboxes). Each action has: ID, title, acceptance
criteria, dependencies, touched areas. Micro-actions live in `.local_todo.md`.

---

## Phase 0 — Bootstrap & Infrastructure
**Exit criterion:** Repo builds, formats, lints, runs CI; `darm` CLI skeleton exists.

- [x] **F0-A1** — Repository layout and CMake configuration
  - Acceptance: `cmake --preset=default` configures; `cmake --build build` compiles empty project; targets: `darm` (CLI), `darm_lib` (compiler/VM), `darm_test` (test runner)
  - Depends on: —
  - Areas: `CMakeLists.txt`, `CMakePresets.json`, `cmake/`, `src/`, `include/`, `tests/`, `.gitignore`

- [ ] **F0-A4** — Test infrastructure and first passing test
  - Acceptance: Catch2 v3 integrated as a pinned, compiled, test-only FetchContent dependency; `darm_test` runs; one trivial test passes; `CTEST_OUTPUT_ON_FAILURE=1 cmake --build build --target test` succeeds
  - Depends on: F0-A1
  - Areas: `tests/`, Catch2 FetchContent configuration

- [ ] **F0-A3** — CLI skeleton and command dispatch
  - Acceptance: `darm --version` prints version; `darm --help` lists commands; `new`, `init`, `run`, `repl`, `build`, `check`, `test`, `fmt`, `doc`, `clean`, `add`, `remove`, `update`, `tree`, `vendor`, `publish`, `lsp`, `replay`, and `fix` dispatch to stubs returning "not implemented"
  - Depends on: F0-A1, F0-A4
  - Areas: `src/cli/`, `include/darm/cli/`, `tests/cli/`

- [ ] **F0-A5** — License headers and project metadata
  - Acceptance: All source files have `// SPDX-License-Identifier: MIT`; `LICENSE` file present; `README.md` with project description
  - Depends on: F0-A1
  - Areas: All source files, `LICENSE`, `README.md`

- [ ] **F0-A2** — Formatting, linting, and CI pipeline
  - Acceptance: GNU-based `clang-format` config committed; `clang-tidy` config committed; GitHub Actions workflow runs on push/PR: configure → build → format-check → lint → test; all green on Linux/macOS/Windows
  - Depends on: F0-A1, F0-A3, F0-A4, F0-A5
  - Areas: `.clang-format`, `.clang-tidy`, `.github/workflows/ci.yml`

---

## Phase 1 — Lexer
**Exit criterion:** Tokenizes all spec examples; produces `NEWLINE`/`INDENT`/`DEDENT`; rejects tabs (`E0003`); tests pass.

- [ ] **F1-A1** — Token types and basic lexer driver
  - Acceptance: Token enum covers all classes from spec (Appendix A/B); lexer reads UTF-8 file, normalizes CRLF→LF, emits tokens to vector; handles EOF
  - Depends on: F0-A1
  - Areas: `src/lexer/`, `include/darm/lexer/`

- [ ] **F1-A2** — Keywords, identifiers, literals, operators, punctuation
  - Acceptance: Recognizes all keywords (Appendix B); identifiers per XID_Start/Continue (NFC normalization); integer/float/char/string/raw string literals with suffixes; multi-char operators; rejects unknown escapes (`E0007`), invalid char (`E0006`), bad underscores (`E0005`)
  - Depends on: F1-A1
  - Areas: `src/lexer/`

- [ ] **F1-A3** — Whitespace, indentation, NEWLINE/INDENT/DEDENT
  - Acceptance: 4-space indent unit; tab in indent → `E0003`; uniform indent levels; blank/comment lines ignored; dedent to unopened level → `E0004`; continuation lines (inside delimiters, after binary op/comma/`where`, next line starts with `.`/op); no semicolons (`E0008`)
  - Depends on: F1-A1
  - Areas: `src/lexer/`

- [ ] **F1-A4** — Comments and doc comments
  - Acceptance: `//` line, `///` doc, `//!` module doc, `/* */` nesting; unterminated block → `E0009`; doc comments attached to following item
  - Depends on: F1-A1
  - Areas: `src/lexer/`

- [ ] **F1-A5** — Lexer test suite (spec-derived fixtures)
  - Acceptance: Tests cover every lexical rule in `docs/en/02-lexical-structure.md` and Appendix A; fixtures in `tests/fixtures/lexer/`; golden token streams verified
  - Depends on: F1-A1, F1-A2, F1-A3, F1-A4
  - Areas: `tests/lexer/`, `tests/fixtures/lexer/`

---

## Phase 2 — Parser (AST)
**Exit criterion:** Parses all spec examples; produces typed AST; reports parse errors (`E01xx`); handles indentation blocks via INDENT/DEDENT.

- [ ] **F2-A1** — AST node definitions and arena allocator
  - Acceptance: Node kinds for all grammar rules (Appendix A); arena-based allocation for memory efficiency; source spans on every node; visitor pattern for traversal
  - Depends on: F0-A1
  - Areas: `src/ast/`, `include/darm/ast/`

- [ ] **F2-A2** — Parser driver and precedence climbing
  - Acceptance: Recursive descent with precedence climbing for expressions (Appendix B precedence table); consumes lexer tokens including INDENT/DEDENT; produces AST or error list
  - Depends on: F1-A5, F2-A1
  - Areas: `src/parser/`

- [ ] **F2-A3** — Module, item, and declaration parsing
  - Acceptance: `mod`, `use`, `fn`, `struct`, `enum`, `trait`, `impl`, `const`, `type`; attributes; visibility; generics and where-clauses; unit structs; enum variants (unit/tuple/record)
  - Depends on: F2-A2
  - Areas: `src/parser/`

- [ ] **F2-A4** — Statement and expression parsing
  - Acceptance: `let` (with pattern, type, init), expression statements, blocks, `if`/`elif`/`else`, `if let`, `while`/`while let`, `loop`, `for`, `match` with guards, `return`, `break`/`continue` (with labels), `spawn move`, closures (expr and block), range expressions, postfix ops (call, index, field, `?`, turbofish)
  - Depends on: F2-A2
  - Areas: `src/parser/`

- [ ] **F2-A5** — Pattern parsing
  - Acceptance: All patterns from Appendix A: literal, wildcard, binding, binding-with-pattern (`@`), tuple, array, slice rest (`..`), enum variants (all forms), struct, range, or-pattern (`|`), reference (`&`/`&mut`)
  - Depends on: F2-A2
  - Areas: `src/parser/`

- [ ] **F2-A6** — Parser test suite (spec-derived)
  - Acceptance: Round-trip tests for all grammar examples in spec; error tests for every `E01xx` code; fixtures in `tests/fixtures/parser/`
  - Depends on: F2-A1 through F2-A5
  - Areas: `tests/parser/`, `tests/fixtures/parser/`

---

## Phase 3 — Name Resolution & Module System
**Exit criterion:** Resolves all names, imports, visibility; detects cycles (`E0206`); builds module graph; produces `Darm.toml` metadata.

- [ ] **F3-A1** — Module graph and `Darm.toml` parsing
  - Acceptance: Parses `Darm.toml` (package, dependencies, features, lib, bins, profiles); resolves file-system module tree (`mod physics` → `physics.darm` or `physics/mod.darm`); ambiguity error (`E0205`)
  - Depends on: F0-A3, F2-A6
  - Areas: `src/resolve/`, `src/package/`

- [ ] **F3-A2** — Name resolution and visibility
  - Acceptance: Resolves paths (`crate::`, `super::`, `self::`, absolute, external packages); `use` with braces, `as`, glob; `pub` and `pub use`; private by default; duplicate import error (`E0207`); shadowing rules
  - Depends on: F3-A1
  - Areas: `src/resolve/`

- [ ] **F3-A3** — Module initialization order and cycle detection
  - Acceptance: Topological sort of module dependencies; initialization runs in dependency order then declaration order; cycle detection (`E0206`); module-level `let mut` rejected (`E0212`); non-`Sync` module binding rejected (`E0902`)
  - Depends on: F3-A2
  - Areas: `src/resolve/`

- [ ] **F3-A4** — Feature flags and conditional compilation (`#[cfg]`)
  - Acceptance: Evaluates `feature:`, `debug`, `release`, `not()`, `all()`, `any()`; removes items before type checking; feature-gated public API documented
  - Depends on: F3-A1
  - Areas: `src/resolve/`, `src/ast/`

- [ ] **F3-A5** — Resolution test suite
  - Acceptance: Tests for all module layouts, import forms, visibility, cycles, feature combinations; fixtures in `tests/fixtures/resolve/`
  - Depends on: F3-A1 through F3-A4
  - Areas: `tests/resolve/`, `tests/fixtures/resolve/`

---

## Phase 4 — Type System & Type Checking
**Exit criterion:** Type checks all spec examples; infers locals; checks generics, traits, exhaustiveness; reports `E03xx`/`E05xx`/`E06xx`.

- [ ] **F4-A1** — Type representation and type context
  - Acceptance: Type IR for primitives, tuples, arrays, slices, references, functions, closures, structs, enums, traits, `dyn Trait`, `impl Trait`, type aliases, generics; type equality and subtyping; `Sized`/`?Sized`
  - Depends on: F3-A5
  - Areas: `src/types/`, `include/darm/types/`

- [ ] **F4-A2** — Primitive types and literal typing
  - Acceptance: `bool`, integers (i8..i128, isize, u8..u128, usize), floats (f32, f64), `char`, `str`, `String`, `()`, `!`; default integer `i32`, float `f64`; literal suffixes override; overflow error (`E0304`)
  - Depends on: F4-A1
  - Areas: `src/types/`, `src/check/`

- [ ] **F4-A3** — Compound types: tuples, arrays, slices, references
  - Acceptance: Tuple indexing, array length in type, slice coercion, reference borrowing rules, lifetime elision (three rules), `'static`
  - Depends on: F4-A1
  - Areas: `src/types/`, `src/check/`

- [ ] **F4-A4** — Structs, enums, and nominal types
  - Acceptance: Record structs, unit structs; enum variants (unit/tuple/record); field privacy; construction with shorthand; pattern matching
  - Depends on: F4-A1
  - Areas: `src/types/`, `src/check/`

- [ ] **F4-A5** — Generics and monomorphization
  - Acceptance: Generic params with bounds (`T: Trait + Other`); `where` clauses; monomorphization per concrete instantiation; turbofish (`::<T>`); `Sized` requirement
  - Depends on: F4-A1
  - Areas: `src/types/`, `src/check/`, `src/mono/`

- [ ] **F4-A6** — Traits and trait resolution
  - Acceptance: Required/provided methods, associated consts/types; `impl Trait for Type`; method resolution order (inherent first, then traits); ambiguity (`E0504`); blanket impls; object safety rules; auto traits `Send`/`Sync`
  - Depends on: F4-A1
  - Areas: `src/types/`, `src/check/`, `src/traits/`

- [ ] **F4-A7** — Type inference and unification
  - Acceptance: Local inference from initializer; function boundaries not crossed; empty collections need annotation; closure inference from expected type; branch unification (`if`/`match`/blocks); `!` unifies with any
  - Depends on: F4-A1
  - Areas: `src/check/`, `src/infer/`

- [ ] **F4-A8** — Conversions, casts, and coercions
  - Acceptance: Implicit coercions (six kinds); explicit `as` casts with numeric rules; `From`/`Into`/`TryFrom`/`TryInto`; no implicit numeric conversions
  - Depends on: F4-A1
  - Areas: `src/check/`

- [ ] **F4-A9** — Exhaustiveness and control flow checking
  - Acceptance: `match` exhaustiveness (`E0610`) with missing variant diagnostic; `if` as expression requires same type; unreachable arm warning (`W0201`); divergent expressions (`!`)
  - Depends on: F4-A1
  - Areas: `src/check/`

- [ ] **F4-A10** — Type checker test suite
  - Acceptance: Tests for every type rule in `docs/en/03-types.md`, `04-functions-and-closures.md`, `05-control-flow.md`, `06-error-handling.md`, `09-metaprogramming.md`; fixtures in `tests/fixtures/typecheck/`
  - Depends on: F4-A1 through F4-A9
  - Areas: `tests/typecheck/`, `tests/fixtures/typecheck/`

---

## Phase 5 — Ownership & Borrow Checking
**Exit criterion:** Accepts valid ownership code; rejects moves, borrow violations, lifetime errors (`E04xx`/`E0502`); NLL implemented.

- [ ] **F5-A1** — Move semantics and `Copy`/`Clone`
  - Acceptance: Ownership transfer on assignment, call, return, container insert, capture, send; moved-from bindings unusable; conditional moves per branch; `Copy` implicit, `Clone` explicit; `Copy` requires all fields `Copy` and no `Drop`
  - Depends on: F4-A10
  - Areas: `src/borrow/`, `src/check/`

- [ ] **F5-A2** — Borrow checking with NLL
  - Acceptance: Shared (`&T`) vs exclusive (`&mut T`) — aliasing XOR mutability; NLL: borrows end at last use; borrow errors with diagnostic spans (`E0502`); `&mut T` → `&T` coercion
  - Depends on: F5-A1
  - Areas: `src/borrow/`

- [ ] **F5-A3** — Lifetimes and lifetime parameters
  - Acceptance: Explicit lifetime parameters (`'a`); elision rules (three); `'static`; struct/enum lifetime params; borrow of input returned with correct lifetime
  - Depends on: F5-A1
  - Areas: `src/borrow/`, `src/types/`

- [ ] **F5-A4** — Drop and destruction order
  - Acceptance: Reverse declaration order for locals; declaration order for struct fields; index order for tuples/arrays; closure captures unspecified but before closure free; `Drop` impl runs; panic in `Drop` aborts actor
  - Depends on: F5-A1
  - Areas: `src/borrow/`, `src/lower/`

- [ ] **F5-A5** — Interior mutability and arena regions
  - Acceptance: `Cell<T>` (Copy only), `RefCell<T>` (runtime borrow, panic on conflict), `Mutex<T>`/`RwLock<T>` (blocking), atomics; `Region` bump allocator with `alloc`, `alloc_slice`, `alloc_string`, `vec`, `reset`; region refs borrow region; region not `Send`
  - Depends on: F5-A1
  - Areas: `src/borrow/`, `src/stdlib/region/`

- [ ] **F5-A6** — Borrow checker test suite
  - Acceptance: Tests for all ownership rules in `docs/en/07-memory-model.md`; NLL cases; region patterns; error codes `E0382`, `E0502`, `E04xx`; fixtures in `tests/fixtures/borrow/`
  - Depends on: F5-A1 through F5-A5
  - Areas: `tests/borrow/`, `tests/fixtures/borrow/`

---

## Phase 6 — Lowering & IR
**Exit criterion:** Lowers typed AST to register-based IR; constant folding; produces verifiable IR.

- [ ] **F6-A1** — IR definition and register allocation (per function)
  - Acceptance: SSA-style or register-based IR; fixed register count per function; virtual registers; basic blocks; control flow graph; function prototypes with param/return types
  - Depends on: F5-A6
  - Areas: `src/lower/`, `include/darm/ir/`

- [ ] **F6-A2** — Expression lowering
  - Acceptance: All expression forms lowered to IR instructions; arithmetic, logic, comparison, casts, calls, method calls, field/index access, struct/enum construction, closures, `?` operator, `as` casts
  - Depends on: F6-A1
  - Areas: `src/lower/`

- [ ] **F6-A3** — Control flow lowering
  - Acceptance: `if`/`elif`/`else`, `match` (decision tree), loops (`while`, `loop`, `for` desugared to `while let`), `break`/`continue` with labels, `return`, `spawn`
  - Depends on: F6-A1
  - Areas: `src/lower/`

- [ ] **F6-A4** — Pattern lowering
  - Acceptance: Pattern matching compiled to decision tree; guards; binding extraction; or-patterns; slice rest patterns
  - Depends on: F6-A1
  - Areas: `src/lower/`

- [ ] **F6-A5** — Constant folding and comptime evaluation
  - Acceptance: `comptime fn` evaluation at compile time; `const` items folded; budget limits (`E0211`); panic in comptime → compile error
  - Depends on: F6-A1
  - Areas: `src/lower/`, `src/comptime/`

- [ ] **F6-A6** — Lowering test suite
  - Acceptance: IR dumps for spec examples; verification that IR passes verifier; fixtures in `tests/fixtures/lower/`
  - Depends on: F6-A1 through F6-A5
  - Areas: `tests/lower/`, `tests/fixtures/lower/`

---

## Phase 7 — Bytecode Generation & Verification
**Exit criterion:** Emits valid `.dbm` (format v1); passes verifier; loads in VM.

- [ ] **F7-A1** — Bytecode container (`.dbm`) writer
  - Acceptance: Header (magic, version, flags, section table); sections in order: Strings, Types, Functions, Code, Globals, Exports, Imports, Capabilities, Debug, Metadata; 8-byte alignment; CRC-32 checksum
  - Depends on: F6-A6
  - Areas: `src/codegen/`, `include/darm/bytecode/`

- [ ] **F7-A2** — Instruction selection and encoding
  - Acceptance: All opcodes from Appendix C emitted; compact forms where applicable; jump offsets relative; register operands within frame count; constant pool indices correct
  - Depends on: F7-A1
  - Areas: `src/codegen/`

- [ ] **F7-A3** — Type descriptors and function prototypes
  - Acceptance: Type section with kind, flags, name, size, align, fields; function section with name, flags, params, return, register count, code offset/length, locals
  - Depends on: F7-A1
  - Areas: `src/codegen/`

- [ ] **F7-A4** — Module globals, exports, imports, capabilities
  - Acceptance: Globals with init order; exports for `#[export]` functions (host-compatible types); imports by module name and symbol; capabilities declared
  - Depends on: F7-A1
  - Areas: `src/codegen/`

- [ ] **F7-A5** — Bytecode verifier
  - Acceptance: Checks: section bounds/alignment, index ranges, jump targets, register bounds, call arity, `PCALL_BEGIN`/`END` balanced, function termination, capability names, import resolution; rejects with `E0803` + location
  - Depends on: F7-A1
  - Areas: `src/verify/`

- [ ] **F7-A6** — Debug information
  - Acceptance: Source map (offset → line/column), local names/scopes, function names; optional in release; stripped unless `debug-info = true`
  - Depends on: F7-A1
  - Areas: `src/codegen/`

- [ ] **F7-A7** — Codegen test suite
  - Acceptance: Round-trip: compile spec examples → `.dbm` → verify → disassemble matches expected; golden `.dbm` fixtures in `tests/fixtures/codegen/`
  - Depends on: F7-A1 through F7-A6
  - Areas: `tests/codegen/`, `tests/fixtures/codegen/`

---

## Phase 8 — Virtual Machine (Interpreter)
**Exit criterion:** Executes all spec examples; register-based; actors, channels, limits, panics, `pcall`, hot reload boundaries.

- [ ] **F8-A1** — VM core: value representation, stack, frames
  - Acceptance: 16-byte tagged `DarmValue` (Appendix C); value stack for call frames; instruction pointer, frame pointer; constant pool ref; module globals; actor heap with limit
  - Depends on: F7-A7
  - Areas: `src/vm/`, `include/darm/vm/`

- [ ] **F8-A2** — Instruction interpreter
  - Acceptance: Implements all opcodes (Appendix C); register operations; arithmetic with overflow panic; bitwise; comparisons; jumps; calls (regular, method, native, value, tail); tuple/array/struct/enum construction; field/index access; enum tag; closures/upvalues; iterators; spawn/send/recv; panic/pcall; casts; type check
  - Depends on: F8-A1
  - Areas: `src/vm/`

- [ ] **F8-A3** — Actor model and scheduler
  - Acceptance: Actor with own heap, stack, mailbox; `spawn move` creates actor; cooperative scheduling at preemption points (call, back-edge, blocking recv); `ActorHandle` with `join`, `is_finished`, `stop`, `id`; cancellation (`PanicKind::Cancelled`)
  - Depends on: F8-A1
  - Areas: `src/vm/actor/`, `src/stdlib/sync/`

- [ ] **F8-A4** — Channels and message passing
  - Acceptance: `channel::<T>(capacity)`; `Sender<T>` (cloneable), `Receiver<T>` (single owner); `send`/`recv`/`try_recv`/`len`/`is_empty`/`is_closed`; `SendError` returns message; `T: Send` enforced; bounded/unbounded
  - Depends on: F8-A3
  - Areas: `src/vm/actor/`, `src/stdlib/sync/`

- [ ] **F8-A5** — Limits and preemption
  - Acceptance: `memory_limit`, `step_limit`, `max_call_depth`, `max_actors`, `max_modules`; step counted per instruction; preemption at calls, back-edges, blocking ops; limits raise panics or return status codes
  - Depends on: F8-A1
  - Areas: `src/vm/`

- [ ] **F8-A6** — Panics, unwinding, and `pcall`
  - Acceptance: Panic sources (explicit, assert, unwrap, bounds, overflow, OOM, stack, host); unwind runs `Drop` in reverse; stops at `pcall` or actor boundary; `pcall` returns `Result<T, Panic>`; `Panic` struct with message/kind; panic across `#[export]` → `DARM_PANIC`
  - Depends on: F8-A1
  - Areas: `src/vm/`

- [ ] **F8-A7** — Native module interface
  - Acceptance: `darm_register_module` with `DarmNativeModule`; native functions receive `DarmValue*` args, return `DarmStatus`; capability checks; `darm_set_error` for messages; reentrant calls up to depth limit
  - Depends on: F8-A1
  - Areas: `src/vm/native/`, `include/darm/darm.h`

- [ ] **F8-A8** — VM test suite
  - Acceptance: Executes all spec examples from `docs/en/`; actor patterns; channel patterns; limit enforcement; panic/`pcall`; native calls; fixtures in `tests/fixtures/vm/`
  - Depends on: F8-A1 through F8-A7
  - Areas: `tests/vm/`, `tests/fixtures/vm/`

---

## Phase 9 — Standard Library (Core)
**Exit criterion:** Prelude and core modules (`core`, `string`, `collections`, `math`, `iter`, `time`, `io`, `sync`, `region`, `random`, `log`, `test`, `ffi`) implemented and tested.

- [ ] **F9-A1** — Prelude and `core` traits
  - Acceptance: `Option`, `Result`, `Vec`, `Map`, `Set`, `String`, `Box`, `Rc`, `Arc`, `panic`, `assert*`, `print*`, `format`, core traits, `Iterator`, `IntoIterator`, `Ordering`, `Send`, `Sync`, `Sized`, `size_of`, `align_of`, `type_name`
  - Depends on: F8-A8
  - Areas: `src/stdlib/prelude/`, `src/stdlib/core/`

- [ ] **F9-A2** — `string` module
  - Acceptance: `String` (new, with_capacity, from, len, push, push_str, clear, capacity, reserve, truncate, as_str, into_bytes); `str` methods (len, chars, bytes, contains, starts_with, find, split, trim, to_lowercase, replace, repeat, parse, as_bytes); UTF-8 boundary checks
  - Depends on: F8-A8
  - Areas: `src/stdlib/string/`

- [ ] **F9-A3** — `collections` module
  - Acceptance: `Vec<T>` (full API), `Map<K,V>` (hash map, unspecified iteration), `Set<T>`, `BTreeMap<K,V>` (deterministic), `BTreeSet<T>`, `Deque<T>`, `BinaryHeap<T>`, `RegionVec<T>`, `RegionString`
  - Depends on: F8-A8
  - Areas: `src/stdlib/collections/`

- [ ] **F9-A4** — `math` module
  - Acceptance: Scalar math on f32/f64 (abs, sqrt, sin, cos, exp, log, floor, ceil, round, clamp, lerp, constants); integer helpers (gcd, lcm, checked/wrapping/saturating ops)
  - Depends on: F8-A8
  - Areas: `src/stdlib/math/`

- [ ] **F9-A5** — `iter` module
  - Acceptance: `Iterator` trait; all adapters (map, filter, filter_map, enumerate, zip, take, skip, chain, rev, peekable, flat_map, step_by, inspect); consumers (collect, fold, reduce, count, sum, product, any, all, find, position, min, max, for_each); ranges
  - Depends on: F8-A8
  - Areas: `src/stdlib/iter/`

- [ ] **F9-A6** — `time`, `io`, `random`, `log` modules
  - Acceptance: `Duration`, `Instant` (capability-gated); `Reader`/`Writer`, `File`, `BufReader`, `BufWriter`, `fs` functions (capability-gated); `Rng` (seeded, entropy); `Level` + logging functions (host callback)
  - Depends on: F8-A8
  - Areas: `src/stdlib/time/`, `src/stdlib/io/`, `src/stdlib/random/`, `src/stdlib/log/`

- [ ] **F9-A7** — `region`, `sync` (actors/channels/locks/atomics), `test`, `ffi`
  - Acceptance: `Region` (bump allocator); `sync` (channel, ActorHandle, Reply, Mutex, RwLock, Arc, Weak, atomics, par_map/par_for); `test` (assert, assert_eq, should_panic); `ffi` (HostHandle, HostValue, NativeModule)
  - Depends on: F8-A8
  - Areas: `src/stdlib/region/`, `src/stdlib/sync/`, `src/stdlib/test/`, `src/stdlib/ffi/`

- [ ] **F9-A8** — Stdlib test suite
  - Acceptance: Unit tests for every public function; integration tests using stdlib; deterministic (seeded RNG, virtual clock); fixtures in `tests/fixtures/stdlib/`
  - Depends on: F9-A1 through F9-A7
  - Areas: `tests/stdlib/`, `tests/fixtures/stdlib/`

---

## Phase 10 — Hot Reload
**Exit criterion:** Host can reload module at safe points; `#[persist]` state preserved; fingerprints checked; rollback on failure.

- [ ] **F10-A1** — Type fingerprints and compatibility
  - Acceptance: Fingerprint for functions, structs, enums, traits, constants; covers kind, name, generics, signatures, field order/types, variant shapes; compatible/incompatible rules from spec
  - Depends on: F7-A7, F9-A8
  - Areas: `src/reload/`, `src/codegen/`

- [ ] **F10-A2** — Reload protocol and state preservation
  - Acceptance: Host calls `darm_reload`; compile+verify; fingerprint compare; wait for safe points (between calls, after message, loop back-edge); swap function table; rebind `#[persist]` bindings; preserve mailbox for `#[persist]` messages; epoch increment
  - Depends on: F10-A1
  - Areas: `src/reload/`, `src/vm/`

- [ ] **F10-A3** — Struct/enum migration (`#[migrate]`)
  - Acceptance: `#[migrate(from: N)]` hook; receives untyped old value, returns new type; runs once per value; deterministic, no side effects, no blocking; `#[migrate]` is Experimental
  - Depends on: F10-A2
  - Areas: `src/reload/`

- [ ] **F10-A4** — Failure modes and rollback
  - Acceptance: Compile error, missing import, capability denied, fingerprint mismatch, migration panic, checkpoint failure → old module stays live, old state restored; report with mismatch span
  - Depends on: F10-A2
  - Areas: `src/reload/`

- [ ] **F10-A5** — Stale handles and host API
  - Acceptance: Epoch on function values, closures, actor handles, module handles; `StaleHandle` on old epoch use; host re-fetches exports after reload; `darm_reload` API with options/report
  - Depends on: F10-A2
  - Areas: `src/reload/`, `include/darm/darm.h`

- [ ] **F10-A6** — Hot reload test suite
  - Acceptance: Reload compatible changes (body, new items); reject incompatible (signature, field reorder, variant removal); persist state across reload; migrate with `#[migrate]`; actor mailbox preserved; fixtures in `tests/fixtures/reload/`
  - Depends on: F10-A1 through F10-A5
  - Areas: `tests/reload/`, `tests/fixtures/reload/`

---

## Phase 11 — Embedding & C API
**Exit criterion:** `darm.h` stable; host can open state, register natives, load modules, call exports, handle errors, hot reload.

- [ ] **F11-A1** — C API header (`darm/darm.h`) and ABI
  - Acceptance: All types/functions from `docs/en/15-embedding.md` and Appendix C; `DARM_API_VERSION`; `api_size` for forward compat; little-endian; stable `DarmValue` layout
  - Depends on: F8-A7, F10-A5
  - Areas: `include/darm/darm.h`

- [ ] **F11-A2** — State lifecycle and configuration
  - Acceptance: `darm_config_default`, `darm_open`, `darm_close`; limits (memory, steps, call depth, actors, modules); capabilities grant/revoke; log callback; userdata
  - Depends on: F11-A1
  - Areas: `src/api/`

- [ ] **F11-A3** — Module loading (file, source, bytecode)
  - Acceptance: `darm_load_file`, `darm_load_source`, `darm_load_bytecode`; import resolution from native modules and loaded Darm modules; `darm_module_release`, `darm_module_reset`
  - Depends on: F11-A2
  - Areas: `src/api/`

- [ ] **F11-A4** — Function calling and value API
  - Acceptance: `darm_get_function`, `darm_call`, `darm_call_name`; `DarmValue` constructors/accessors/release; array/map/struct builders; tag predicates
  - Depends on: F11-A2
  - Areas: `src/api/`

- [ ] **F11-A5** — Error handling and capabilities
  - Acceptance: `DarmStatus` enum; `darm_last_error`, `darm_clear_error`, `darm_set_error`, `darm_status_name`; `DarmCapability` grant/revoke/check; capability-gated native functions
  - Depends on: F11-A2
  - Areas: `src/api/`

- [ ] **F11-A6** — C++ wrapper (`darm/darm.hpp`)
  - Acceptance: RAII wrappers for `State`, `Module`, `Function`, `Value`; no overhead beyond destructors; example in `docs/en/15-embedding.md` compiles
  - Depends on: F11-A1
  - Areas: `include/darm/darm.hpp`

- [ ] **F11-A7** — Embedding test suite
  - Acceptance: Host program embedding Darm: open → register native → load bytecode → call export → handle panic → hot reload → close; CI runs on Linux/macOS/Windows
  - Depends on: F11-A1 through F11-A6
  - Areas: `tests/embedding/`

---

## Phase 12 — CLI Tooling (Full)
**Exit criterion:** All `darm` commands from `docs/en/14-tooling.md` implemented and tested.

- [ ] **F12-A1** — `darm new` / `init` / `add` / `remove` / `update` / `tree` / `vendor` / `publish`
  - Acceptance: Package creation with `Darm.toml`, `src/`, `.gitignore`; manifest editing; lockfile resolution; dependency graph; vendoring; publish validation (fmt, check, test)
  - Depends on: F0-A3, F3-A1
  - Areas: `src/cli/commands/`

- [ ] **F12-A2** — `darm run` / `build` / `check` / `test` / `fmt` / `doc` / `clean` / `repl`
  - Acceptance: In-memory compile+run; bytecode emit (`--emit bytecode/metadata`); check-only; test runner (unit + integration, filter, nocapture); formatter (idempotent, `--check`); doc gen; clean; REPL with commands
  - Depends on: F7-A7, F8-A8, F9-A8
  - Areas: `src/cli/commands/`

- [ ] **F12-A3** — `darm lsp` (Language Server Protocol)
  - Acceptance: Diagnostics, go-to-def, references, rename, hover, completion, symbols, formatting, code actions; uses `darm check` internally; caches metadata
  - Depends on: F3-A5, F4-A10, F5-A6
  - Areas: `src/lsp/`

- [ ] **F12-A4** — `darm fix` (edition migration)
  - Acceptance: Mechanical migrations for edition changes; `--dry-run`; reports manual changes as diagnostics
  - Depends on: F12-A2
  - Areas: `src/cli/commands/fix/`

- [ ] **F12-A5** — CLI test suite
  - Acceptance: End-to-end tests for every command; `--message-format json` verified; exit codes; environment variables; fixtures in `tests/fixtures/cli/`
  - Depends on: F12-A1 through F12-A4
  - Areas: `tests/cli/`, `tests/fixtures/cli/`

---

## Phase 13 — Diagnostics, Security & Polish
**Exit criterion:** Diagnostic quality per spec; security model enforced; performance baseline; docs complete.

- [ ] **F13-A1** — Diagnostic rendering (human + JSON)
  - Acceptance: Human format with spans, labels, notes, help; JSON schema versioned; error codes stable; every user-triggerable diagnostic documented
  - Depends on: F4-A10, F5-A6, F7-A5
  - Areas: `src/diag/`

- [ ] **F13-A2** — Lint system
  - Acceptance: Lint levels (allow/warn/deny); groups (unused, unreachable, naming, deprecated, safety, style); `#[allow]`, `#[warn]`, `#[deny]`, CLI overrides; `#[must_use]` enforced
  - Depends on: F4-A10
  - Areas: `src/lint/`

- [ ] **F13-A3** — Security model enforcement
  - Acceptance: No ambient authority; capability checks at load and call; limits enforced by VM; no `unsafe`/raw pointers in script; supply chain (lockfile, frozen, vendor); deterministic mode
  - Depends on: F8-A5, F11-A5
  - Areas: `src/vm/`, `src/api/`

- [ ] **F13-A4** — Performance baseline and profiling
  - Acceptance: Benchmarks for compile time, VM throughput, memory; regression detection in CI; profile-guided optimization candidates
  - Depends on: F8-A8
  - Areas: `benches/`

- [ ] **F13-A5** — Documentation and examples
  - Acceptance: `darm doc` generates complete HTML; all public API documented with examples; `docs/en/` mirrored in generated docs; example projects in `examples/`
  - Depends on: F9-A8, F12-A2
  - Areas: `docs/`, `examples/`

---

## Phase 14 — Beta Release Preparation
**Exit criterion:** All Beta criteria met; release artifacts produced.

- [ ] **F14-A1** — Platform validation (Tier 1)
  - Acceptance: All tests pass on Linux x86-64 (GCC/Clang), macOS x86-64/arm64, Windows x86-64 (MSVC); WASM (Tier 2) builds
  - Depends on: All previous phases
  - Areas: CI, build configs

- [ ] **F14-A2** — Compatibility guarantees documented
  - Acceptance: Edition, package semver, bytecode format, C API stability policies finalized in `docs/en/appendix-d-compatibility.md`
  - Depends on: F11-A1, F7-A1
  - Areas: `docs/en/`

- [ ] **F14-A3** — Release artifacts and packaging
  - Acceptance: `darm` binary + `libdarm.a/.so/.dylib/.dll` + `darm.h` + `darm.hpp`; installable via CMake; GitHub Release with checksums
  - Depends on: F0-A1, F11-A1
  - Areas: `cmake/`, `.github/workflows/release.yml`

- [ ] **F14-A4** — Beta announcement and migration guide
  - Acceptance: `CHANGELOG.md` v0.1.0; migration guide from preview; known limitations documented
  - Depends on: All previous
  - Areas: `CHANGELOG.md`, `docs/en/`

---

**Total: 14 Phases, ~85 Actions.** Each action is a single checkbox.
Micro-actions for the current action live in `.local_todo.md`.