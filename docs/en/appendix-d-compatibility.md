# Appendix D: Compatibility and Versioning

Darm separates three version axes so that a change in one does not silently
break another:

| Axis | Versioned by | Guarantee |
| --- | --- | --- |
| Language | edition | source compatibility within an edition |
| Package | semver | API compatibility within a major version |
| Runtime | bytecode format + C API | load/ABI compatibility within a major version |

## Editions

- An edition is named by year: `2026` is the current edition.
- The edition is declared in `Darm.toml` and defaults to the compiler's current
  edition for new projects.
- All modules in one package use the same edition.
- Editions may change semantics only for code that opts in.
- A new edition is introduced no more than once per year and never removes the
  previous edition from the compiler immediately.

Editions allow the language to fix mistakes without breaking existing projects.
A package can migrate one edition at a time; `darm fix --edition` applies
mechanical migrations and lists the remaining manual changes.

## Package semver

Packages follow semantic versioning:

- `MAJOR` — incompatible public API change
- `MINOR` — backwards-compatible addition
- `PATCH` — backwards-compatible fix

Rules:

- Public API includes `pub` items, their signatures, trait implementations that
  are part of the contract, feature flags, and capability requirements.
- Adding a required capability is a `MAJOR` change for embedders.
- Adding a variant to a public enum is a `MAJOR` change unless the enum is
  marked `#[non_exhaustive]`.
- Adding a field to a public struct with all-`pub` fields is a `MAJOR` change.
- Changing panic behavior of a public function from “never” to “may” is a
  `MINOR` change, but must be documented.
- Deprecations are `MINOR`; removals are `MAJOR`.

`#[non_exhaustive]` is **Reserved** in v0.1; until it exists, treat all public
enums as exhaustive and plan major versions accordingly.

## Language stability labels

| Label | Promise |
| --- | --- |
| **Stable** | No breaking changes within the edition. |
| **Experimental** | May change or be removed in a minor release; requires opt-in where possible. |
| **Reserved** | Parsed as reserved syntax and rejected; may be enabled in a future edition. |
| **Planned** | Mentioned in the documentation but not implemented. |

Features described in this book are Stable unless labeled otherwise. The
following are Experimental in v0.1:

- `#[migrate]` hot reload hooks
- `darm run --watch`
- `darm reload --dry-run`
- `par_map` and `par_for`
- `sync::Reply<T>`
- bytecode compact instruction forms

The following are Reserved:

- `async`, `await`, futures
- textual macros and user derives
- `unsafe` blocks and raw pointers
- `pub(crate)` and other partial visibility
- tuple structs
- byte strings
- `#[non_exhaustive]`

## Bytecode compatibility

- A module declares a format major and minor version.
- The runtime accepts the same major and a minor less than or equal to its own.
- A module built by a newer compiler with a newer major version is rejected.
- A module built by an older minor version is accepted; missing opcodes are not
  required because older modules do not use them.
- Debug information may be missing; the runtime degrades gracefully.

Bytecode is not a stable exchange format between compilers or third-party
tools. Generate it with the matching compiler version.

## C API compatibility

| Change | Allowed in |
| --- | --- |
| Adding a function | minor |
| Adding a field at the end of a config struct | minor, with `api_size` |
| Adding a status code at the end of the enum | minor |
| Changing a function signature | major |
| Removing a function | major |
| Reordering enum values | major |
| Changing struct field order | major |

Hosts must set `DarmConfig.api_size` and check `darm_api_version()` at startup.
A runtime older than the header ignores trailing config fields it does not know.
A runtime newer than the header rejects missing fields through `api_size`.

## Deprecation policy

1. Mark the item `#[deprecated(note: "...", since: "x.y")]`.
2. Document the replacement.
3. Keep it working for at least two minor releases.
4. Remove it only in a major release or a new edition.

Deprecation warnings are visible by default and can be denied in CI:

```console
$ darm check --deny deprecated
```

## Platform support

| Platform | Status |
| --- | --- |
| Linux x86-64 | Tier 1 |
| Linux aarch64 | Tier 1 |
| macOS x86-64 / aarch64 | Tier 1 |
| Windows x86-64 | Tier 1 |
| WebAssembly (wasm32) | Tier 2 |
| Consoles | Host-provided ports |

Tier 1 means fully tested and supported for embedding. Tier 2 means builds are
provided and bugs are fixed, but some host modules are unavailable.

## Determinism compatibility

A build is reproducible when the compiler version, edition, source, features,
profile, and lockfile are identical. Patch releases of the compiler do not
change code generation for existing modules unless the change fixes a
miscompilation; such fixes are documented in the release notes.

## Migration workflow

```console
$ darm fix --edition 2026 --dry-run
$ darm fix --edition 2026
$ darm check
$ darm test
```

`darm fix` applies only mechanical changes. Semantic changes that require human
judgment are reported as diagnostics with `darm-migrate` suggestions.

## What is not promised

- The internal VM representation of values.
- Hash-map iteration order across versions.
- Error message wording (only codes and structure are stable).
- The set of optimization passes.
- Performance characteristics of a specific release.
- The layout of `.dbm` across major format versions.
