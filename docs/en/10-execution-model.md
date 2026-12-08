# Execution Model

Darm is compiled to bytecode and executed by a register-based virtual machine.
The host owns the runtime state, controls resource limits, and calls into
scripts through a C API. This chapter describes the pipeline, the VM, and the
guarantees the runtime provides.

## Compilation pipeline

```text
source (.darm)
   │  lex
   ▼
tokens
   │  parse
   ▼
syntax tree
   │  resolve names / modules
   ▼
typed tree
   │  type check + ownership check
   ▼
lowered IR
   │  code generation
   ▼
bytecode module (.dbm)
   │  verify
   ▼
executable module
```

Stages:

| Stage | Checks | Fails with |
| --- | --- | --- |
| Lex | UTF-8, indentation, literals | `E00xx` |
| Parse | grammar, block structure | `E01xx` |
| Resolve | names, imports, visibility | `E02xx` |
| Type check | types, generics, traits, exhaustiveness | `E03xx`, `E05xx`, `E06xx` |
| Ownership | moves, borrows, lifetimes | `E04xx` |
| Codegen | lowering, constant folding | `E08xx` |
| Verify | bytecode structure, stack discipline | `E0803` |

Compilation is per module. A module is cached by a hash of:

- its source text
- the fingerprints of its dependencies' public interfaces
- the compiler version and edition
- enabled features and profile settings

`darm check` stops after type and ownership checking. `darm build` continues to
bytecode.

## Bytecode modules

The compiler emits a `.dbm` file containing:

| Section | Contents |
| --- | --- |
| Header | magic, format version, flags, section table |
| Strings | the module's string pool |
| Types | type descriptors and layouts |
| Functions | prototypes, register counts, code offsets |
| Code | instruction stream |
| Globals | module-level binding descriptors |
| Exports | host-callable functions and their signatures |
| Imports | required modules and native symbols |
| Debug | source names, spans, local names |
| Capabilities | capabilities the module declares |
| Checksum | content hash |

The exact layout is specified in [Appendix C](appendix-c-bytecode.md). The
format is versioned; a mismatched version is rejected when loading.

## The virtual machine

### Structure

Each **actor** owns a VM instance with:

- a value stack for call frames
- an instruction pointer and frame pointer
- a constant pool reference shared by the module
- immutable module globals (shared by all actors in the state)
- an actor heap with a fixed upper bound
- a mailbox and scheduler state

Actors never share mutable memory. This is what makes the runtime safe without
a GC or a global lock.

### Values

At the ABI level, a value is a 16-byte tagged structure:

```c
typedef struct {
    uint64_t tag;
    uint64_t payload;
} DarmValue;
```

The payload is an integer, a float bit pattern, a boolean, or a pointer into
actor-managed memory, depending on the tag. The VM may use a different internal
representation, but the C API representation is stable for the duration of an
API major version.

Tags cover: null, bool, i64, u64, f64, string, bytes, array, map, struct, enum,
function, closure, actor handle, sender, receiver, region, host handle, and
error.

### Registers and instructions

Darm uses a register-based instruction set:

- Each function frame has a fixed number of registers determined at compile
  time.
- Most instructions read registers and write one register.
- Constants are loaded from the module constant pool.
- Control flow uses relative jumps.
- Calls pass arguments in a contiguous register window.

A disassembly looks like this:

```text
module hello
  string[0] = "Hello, Darm!"
  fn main() -> () @0
    0000  CONST_R      r0, str[0]
    0003  CALL_NATIVE  r0, #println, 1
    0006  RETURN       r0
```

The opcode set is listed in [Appendix C](appendix-c-bytecode.md#opcodes).

## Starting a program

The host sequence is:

1. `darm_open` creates a `DarmState` with a configuration.
2. Native modules are registered with `darm_register_module`.
3. Bytecode modules are loaded; imports are resolved from the registry.
4. The host either calls `main` or an exported function.
5. `darm_close` destroys the state and all actors.

Loading a module:

- verifies the header and checksum
- resolves imports; missing imports are `DARM_IMPORT_ERROR`
- checks that the module's declared capabilities are granted
- runs module initialization in dependency order
- registers exports

## Determinism

Given the same bytecode, the same inputs, the same configuration, and the same
capability grants, execution is deterministic:

- Instruction scheduling within an actor is sequential.
- Module initialization order is fixed by the dependency graph.
- Hash-map iteration order is **not** specified. Use `BTreeMap` or sort keys
  when iteration order matters.
- Floating-point operations follow IEEE 754; the host may enable a
  fast-math profile, which relaxes `NaN` and signed-zero guarantees. This is
  opt-in.
- Host-provided functions (time, random, I/O) are the only source of
  nondeterminism. The host can inject deterministic implementations for replay
  and tests.

The runtime has no hidden threads and no background GC.

## Limits and preemption

The host sets limits at state creation:

| Limit | Effect when exceeded |
| --- | --- |
| `memory_limit` | allocation panics with `OutOfMemory` |
| `step_limit` | call returns `DARM_STEP_LIMIT` |
| `max_call_depth` | panic `StackOverflow` |
| `max_actors` | `spawn` panics |
| `max_modules` | load returns `DARM_LIMIT_EXCEEDED` |

A **step** is one executed instruction. The VM checks the budget at function
entry and at backward jumps. Native functions do not consume steps unless they
call back into the VM.

Preemption points are:

- function calls
- loop back-edges
- blocking channel operations

At a preemption point, the scheduler may switch actors or deliver a
cancellation request. The VM never preempts in the middle of an instruction, so
individual instructions are atomic with respect to other actors.

## Verification

Before execution, the verifier checks:

- every jump targets an instruction boundary inside the function
- register indices are within the frame's declared register count
- the stack effect of each instruction matches its operands
- call sites match the callee's arity and types where known
- string and type indices are in range
- exception-like operations (`PANIC`) have a valid handler or unwind
- the capability section only names known capabilities

A module that fails verification is never executed. This protects the host from
malformed or malicious bytecode, even when the bytecode was produced by a
different compiler version.

## REPL and scripting mode

The CLI and embedding API can compile and execute a single unit without writing
a `.dbm`:

- `darm run script.darm` compiles in memory and runs `main`.
- `darm repl` compiles each input as a new module that imports the previous
  bindings.
- `darm_load_source` performs the same in-memory compile in an embedding host.

In-memory modules have the same semantics as file modules, except that they
cannot be hot-reloaded unless the host provides the source again.

## Errors during execution

| Situation | Result |
| --- | --- |
| Type or ownership error | compile error; nothing executes |
| Panic in a script | unwinds to `pcall` or the host boundary |
| Capability denied | panic `CapabilityDenied`, host gets `DARM_CAPABILITY_DENIED` |
| Step or memory limit | call aborted; actor remains usable after cleanup |
| Invalid bytecode | load rejected; no code runs |
| Import missing | load rejected |

A failed call does not corrupt the state. The actor is unwound to a consistent
point, and the host can retry or reset the module.

## Performance notes

- Compile once at build time and ship `.dbm` for engines.
- Reuse a `DarmState` across frames; state creation is the expensive step.
- Use regions for per-frame data to avoid allocator traffic.
- Keep hot paths in native functions when the operation is not script-specific.
- Prefer generics over `dyn Trait` in tight loops; monomorphized code inlines.
- Avoid creating large `Map`s per frame; reuse and clear them.
