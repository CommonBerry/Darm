# Diagnostics and Security

Darm treats diagnostics as part of the language: an error message is an
interface. This chapter defines the diagnostic format, the error-code taxonomy,
lint levels, and the security model that embedders rely on.

## Diagnostic anatomy

Every diagnostic has:

- a **severity**: error, warning, note, or help
- a **code**: a stable identifier such as `E0308`
- a **message**: one sentence stating the problem
- **labels**: one or more highlighted spans with short explanations
- optional **notes** and **help**: context and a concrete fix

Human-readable output looks like this:

```text
error[E0308]: mismatched types
  --> src/main.darm:12:18
   |
12 |     let hp: i32 = "full"
   |             ---   ^^^^^^ expected `i32`, found `str`
   |             |
   |             expected due to this type annotation
   |
   = help: parse the string first: `"full".parse::<i32>()`
```

Rules for diagnostic quality:

1. The message states what is wrong without blaming the author.
2. The primary span covers only the offending token or expression.
3. Secondary labels explain related spans.
4. `help` offers an actionable fix, not a general suggestion.
5. Error codes never change meaning; retired codes are not reused.
6. Every diagnostic that can be triggered by user code has a documentation
   anchor.

## Machine-readable diagnostics

`--message-format json` prints one JSON object per line:

```json
{
  "type": "diagnostic",
  "code": "E0308",
  "severity": "error",
  "message": "mismatched types",
  "spans": [
    {
      "file": "src/main.darm",
      "start": { "line": 12, "column": 18 },
      "end": { "line": 12, "column": 24 },
      "label": "expected `i32`, found `str`",
      "primary": true
    }
  ],
  "children": [
    { "level": "help", "message": "parse the string first: ..." }
  ]
}
```

The schema is versioned. Editors should ignore unknown fields and must not
depend on message text.

## Error-code taxonomy

| Range | Area | Examples |
| --- | --- | --- |
| `E00xx` | lexical and formatting | `E0003` tab in indentation |
| `E01xx` | parsing | `E0102` unexpected token |
| `E02xx` | names, modules, packages | `E0201` unresolved name |
| `E03xx` | types and conversions | `E0308` mismatched types |
| `E04xx` | ownership and borrowing | `E0382` use of moved value |
| `E05xx` | traits and generics | `E0502` conflicting borrows |
| `E06xx` | control flow and exhaustiveness | `E0610` non-exhaustive match |
| `E07xx` | runtime limits and capabilities | `E0701` capability denied |
| `E08xx` | tooling and artifacts | `E0803` bytecode verification |
| `E09xx` | concurrency | `E0901` non-`Send` message |
| `W0xxx` | warnings | `W0001` unused variable |
| `W01xx` | style lints | `W0101` naming convention |

Representative codes:

| Code | Meaning | Typical fix |
| --- | --- | --- |
| `E0002` | reserved keyword | rename the identifier |
| `E0003` | tab in indentation | replace with four spaces |
| `E0004` | invalid dedent | align with an open block |
| `E0102` | unexpected token | check operator and delimiter |
| `E0201` | unresolved name | add `use` or fix the path |
| `E0205` | ambiguous module path | keep one of the files |
| `E0206` | module initialization cycle | break the cycle |
| `E0212` | `let mut` at module scope | use an actor, `Mutex<T>`, or local state |
| `E0208` | package dependency cycle | restructure dependencies |
| `E0308` | mismatched types | convert or annotate |
| `E0382` | use of moved value | clone or reorder |
| `E0502` | conflicting borrows | shorten one borrow |
| `E0601` | missing return value | add a final expression |
| `E0610` | non-exhaustive `match` | add the missing arm |
| `E0612` | `?` in a non-fallible function | return `Result`/`Option` |
| `E0701` | capability denied | grant it or remove the call |
| `E0209` | bytecode format version mismatch | rebuild with the matching compiler |
| `E0801` | malformed bytecode structure | rebuild the module |
| `E0802` | bytecode checksum mismatch | rebuild or re-copy the `.dbm` |
| `E0803` | bytecode verification failed | rebuild with a matching compiler |
| `E0901` | non-`Send` message | use `Arc` or send an owned value |
| `E0902` | non-`Sync` module binding | wrap in `Mutex` or pass state explicitly |
| `W0001` | unused variable | prefix with `_` or remove |
| `W0201` | unreachable match arm | remove or reorder |

Runtime failures use the `DARM_*` status codes listed in
[Embedding](15-embedding.md#errors) instead of `E` codes.

## Lints

Lints are warnings with a name and a level:

| Level | Effect |
| --- | --- |
| `allow` | no diagnostic |
| `warn` | warning by default |
| `deny` | compile error |

Control them per item or module:

```darm
#[allow(unused)]
fn placeholder():

#[deny(naming)]
mod strict:
    // ...
```

Command-line overrides:

```console
$ darm check --deny warnings
$ darm check --allow unused
```

Default lint groups:

| Group | Examples |
| --- | --- |
| `unused` | variables, imports, functions |
| `unreachable` | dead code, unreachable arms |
| `naming` | convention violations |
| `deprecated` | use of deprecated items |
| `safety` | ignored `Result`, empty `Drop`, blocking in callbacks |
| `style` | formatter-conflicting constructs |

`#[must_use]` is enforced as a lint: ignoring a `Result`, `Option`, or a value
marked `#[must_use]` emits `W0401`.

## Security model

### Threat model

Darm assumes two kinds of code:

- **Trusted code**: the game's own modules, compiled by the team.
- **Untrusted code**: user mods, downloaded scripts, or plugins.

The runtime protects the host from untrusted code and protects scripts from each
other. It does not protect against a malicious host.

### No ambient authority

A script starts with no capabilities. Every effectful operation requires an
explicit grant:

- file access: `fs.read`, `fs.write`, plus granted roots
- clock and sleeping: `time`
- entropy: `random`
- environment: `env`
- network: `net`
- standard streams: `stdio`
- host subsystems: `gpu`, `audio`, `input`

Native modules declare the capabilities their functions require. The runtime
checks both the module's declaration and the state's grants.

### Sandboxing limits

| Limit | Protects against |
| --- | --- |
| `memory_limit` | allocation bombs |
| `step_limit` | infinite loops |
| `max_call_depth` | stack exhaustion |
| `max_actors` | thread/actor exhaustion |
| `max_modules` | module flooding |
| `timeout_ms` on reload | reload deadlocks |

Limits are enforced by the VM, not by cooperative checks in script code. A
script cannot disable or observe them except by hitting them.

### No `unsafe`

v0.1 has no `unsafe` blocks, no raw pointers, and no user-accessible FFI. Script
code cannot forge pointers, call arbitrary addresses, or break type safety.
Native code is trusted host code and runs outside the sandbox.

### Supply chain

- `Darm.lock` pins exact versions and content hashes.
- `--frozen` forbids network access during builds.
- `darm vendor` supports auditable offline builds.
- Published versions are immutable.
- Registry signatures and provenance attestations are **Planned**; v0.1 relies
  on TLS and content hashes.

Best practices:

- Review every dependency that requests capabilities.
- Grant the smallest set of capabilities per plugin.
- Run untrusted plugins in a separate state with tight limits.
- Keep the runtime and toolchain updated.

### Denial of service

Untrusted code can always consume its own limits. To keep the host responsive:

- Set a step budget per call and treat `DARM_STEP_LIMIT` as a normal outcome.
- Use bounded channels; unbounded queues are an attacker-controlled allocation.
- Avoid calling into untrusted code on the render thread without limits.
- Apply timeouts to native functions that wait on external resources.
- Do not grant `net` or `fs.write` to code that does not need it.

### Secrets

- Environment variables are not readable without `env`.
- Capabilities are not enumerable from script code.
- Host handles are opaque: scripts cannot inspect or forge them.
- Error messages must not include secrets; native functions are responsible for
  sanitizing messages.

### Determinism as a security property

For replay, anti-cheat, and reproducible tests, run with:

- a virtual clock instead of `time`
- a seeded `Rng` instead of `random`
- no `net`
- `--frozen` builds with a locked dependency graph

Under these settings, the same inputs produce the same outputs, and a divergence
indicates a bug or tampering.

## Diagnostics for security events

Capability failures are ordinary diagnostics at the script boundary and status
codes at the host boundary:

```text
error[E0701]: capability `fs.write` is not granted
  --> mods/plugin.darm:31:5
   |
31 |     fs::write("save.dat", data)
   |     ^^^^^^^^^^^^^^^^^^^^^^^^^^^ requires capability `fs.write`
   |
   = note: the host granted: fs.read, time
   = help: ask the host to grant `fs.write` or remove this call
```

The runtime never silently degrades a permission check.

## Checklist for embedders

- Decide which modules run with which capabilities before writing code.
- Set every limit explicitly; defaults are safe but conservative.
- Treat all script errors as data, never as trusted strings for UI.
- Log capability denials; repeated denials often indicate a misconfigured mod.
- Keep native functions small and validate every argument.
- Never expose a raw pointer to script code; use `HostHandle`.
- Test the sandbox with a deliberately hostile script.

## Checklist for script authors

- Handle `Result` and `Option` at API boundaries.
- Do not ignore `#[must_use]` values.
- Avoid `pcall` for logic errors.
- Prefer bounded channels and explicit cancellation.
- Keep allocations out of hot loops; use regions for frame data.
- Do not store `ActorHandle` values across a reload without refreshing them.
