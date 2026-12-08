# Tooling

The `darm` command is the single entry point for compiling, running, testing,
formatting, and documenting Darm code. This chapter describes the command-line
interface, artifacts, configuration, and environment. Tooling is under active
development; items marked **Experimental** may change.

## Command overview

```text
darm <command> [options] [arguments]

Commands:
  new         Create a new package
  init        Add Darm to an existing directory
  run         Compile and execute a target
  repl        Start an interactive session
  build       Compile to bytecode or metadata
  check       Type and ownership checks only
  test        Run unit and integration tests
  fmt         Format source files
  doc         Generate documentation
  clean       Remove build artifacts
  add         Add a dependency
  remove      Remove a dependency
  update      Update the lockfile
  tree        Print the dependency graph
  vendor      Copy dependencies into the package
  publish     Publish to the registry
  lsp         Run the language server on stdio
  replay      Replay a recorded execution trace (Experimental)
```

Global flags:

| Flag | Meaning |
| --- | --- |
| `--message-format human\|json` | diagnostic output format |
| `--color auto\|always\|never` | terminal colors |
| `-q`, `--quiet` | suppress progress output |
| `-v`, `--verbose` | increase log detail |
| `--locked` | fail if the lockfile would change |
| `--frozen` | `--locked` plus no network access |
| `--edition YYYY` | override the edition in the manifest |

## Project commands

### `darm new`

```console
$ darm new arena
$ darm new --lib arena
$ darm new --bin arena
```

Creates a package directory with `Darm.toml`, `src/main.darm` or `src/lib.darm`,
and a `.gitignore`. The package name must be lowercase kebab-case.

### `darm init`

Adds a manifest and source root to the current directory without creating a
subdirectory.

### `darm run`

```console
$ darm run
$ darm run --release
$ darm run --bin tools -- --verbose input.txt
$ darm run script.darm
$ darm run --watch            # Experimental
```

Compiles the selected target in memory and executes it. Arguments after `--`
are passed to the script through `std::env::args`. `--watch` recompiles on file
changes and uses the hot reload API.

### `darm build`

```console
$ darm build
$ darm build --release
$ darm build --emit bytecode
$ darm build --emit metadata
```

Artifacts are written to `target/darm/<profile>/`:

| Artifact | Contents |
| --- | --- |
| `<name>.dbm` | one bytecode module per module |
| `<name>.meta` | public interface metadata for dependents |
| `<name>.dmap` | source map for diagnostics (debug profile) |

`--emit metadata` produces only interface metadata, which is enough to type
check a dependent package without code generation.

### `darm check`

Runs lexing, parsing, name resolution, type checking, and ownership checking.
It does not emit bytecode and does not run anything. Use it in editors and CI
for fast feedback.

### `darm test`

```console
$ darm test
$ darm test --filter physics
$ darm test --nocapture
$ darm test --release
```

- Unit tests are `#[test]` functions in any module.
- Integration tests are files in `tests/`; each file is its own crate that
  imports the library.
- `--filter` matches test names by substring.
- `--nocapture` forwards `print` output to the terminal.
- Tests run in parallel by default; `--test-threads 1` serializes them.

### `darm fmt`

```console
$ darm fmt
$ darm fmt --check
$ darm fmt src/physics.darm
```

Formats source according to the [Style Guide](17-style-guide.md). The formatter
is idempotent and canonical: after formatting, `darm fmt --check` succeeds.
`--check` prints the files that would change and exits with status 1.

The formatter configures:

- four-space indentation; tabs replaced
- maximum line width of 100 columns (soft limit)
- alignment with the opening delimiter or a four-space hanging indent
- trailing commas in multi-line literals
- import ordering and grouping

There is no style configuration file in v0.1. The style is fixed so that all
Darm code looks the same.

### `darm doc`

```console
$ darm doc
$ darm doc --open
$ darm doc --private
```

Generates HTML documentation from `///` and `//!` comments into
`target/doc/`. Code blocks marked `darm` are compiled as doc tests when
`darm test --doc` is used. `--private` includes non-`pub` items.

### `darm clean`

Removes `target/`. `darm clean --all` also clears the global dependency cache.

### `darm repl`

```console
$ darm repl
darm> let x = 21
darm> x * 2
42
```

The REPL compiles each entry as a new module that imports the previous bindings.
It supports multi-line input when a line ends with `:` or an unclosed delimiter.
Bindings are lost on `:reset`.

REPL commands:

| Command | Effect |
| --- | --- |
| `:help` | show commands |
| `:reset` | clear bindings |
| `:type expr` | print the inferred type |
| `:load path` | load a module and import it |
| `:quit` | exit |

## Dependency commands

### `darm add`

```console
$ darm add darm-math
$ darm add darm-json@0.2
$ darm add local-util --path ../local-util
$ darm add pinned --git https://example.com/pinned --rev 9f2c1a
```

Updates `Darm.toml`, resolves the dependency graph, and writes `Darm.lock`.

### `darm remove`

Removes the dependency from the manifest and updates the lockfile. It does not
delete cached sources.

### `darm update`

Re-resolves versions within the manifest constraints and updates `Darm.lock`.
`darm update <name>` updates one dependency. `--precise <version>` pins an exact
version.

### `darm tree`

Prints the dependency graph:

```text
my-game 0.1.0
├── darm-math 0.3.2
│   └── darm-numeric 0.1.4
└── darm-json 0.2.0
```

### `darm vendor`

Copies all dependencies into `vendor/` and rewrites `Darm.toml` to use path
dependencies. Used for offline and auditable builds.

### `darm publish`

Validates the manifest, runs `darm fmt --check`, `darm check`, and `darm test`,
then uploads an immutable package version. Publishing requires a registry token
in the environment or the credentials file.

## Language server

```console
$ darm lsp
```

Runs a Language Server Protocol server over stdin/stdout. Supported features:

- diagnostics (parse, type, ownership, lint)
- go to definition, find references, rename
- hover with types and documentation
- completion
- document and workspace symbols
- formatting
- code actions for common diagnostics

The server uses `darm check` internally and caches module metadata. Editors
should launch one server per workspace.

## Profiles

| Profile | Default settings |
| --- | --- |
| `debug` | debug assertions on, overflow checks on, source maps on |
| `release` | debug assertions off, overflow checks on, source maps off |
| `test` | like debug, plus test-only items |

`overflow-checks` defaults to `true` in both profiles. A project may disable it
in `release`, but the language recommends leaving it on: overflow is a bug.
Profile settings live under `[profile.debug]` and `[profile.release]` in the
manifest.

## Exit codes

| Code | Meaning |
| --- | --- |
| 0 | success |
| 1 | general failure (compile error, test failure, panic) |
| 2 | usage error (bad flags or arguments) |
| 3 | dependency resolution failure |
| 4 | network or registry failure |
| 5 | internal tool error |
| 101 | script terminated by panic through the CLI |

## Environment variables

| Variable | Effect |
| --- | --- |
| `DARM_LOG` | log filter, e.g. `debug` or `darm::resolve=trace` |
| `DARM_BACKTRACE` | `1` enables panic stack traces in diagnostics |
| `DARM_CACHE_DIR` | overrides the global cache location |
| `DARM_REGISTRY` | overrides the registry URL |
| `DARM_TOKEN` | registry authentication token |
| `DARM_OFFLINE` | `1` forbids network access |
| `NO_COLOR` | disables colored output |

## Diagnostics output

Human format is the default. JSON format is intended for editors and CI:

```console
$ darm check --message-format json
{"type":"diagnostic","code":"E0308","severity":"error","message":"...","spans":[...]}
```

One JSON object is printed per line. The schema is documented in
[Diagnostics](16-diagnostics-and-security.md#machine-readable-diagnostics).

## Reproducible builds

- Commit `Darm.lock` for applications.
- Use `darm build --frozen` in CI to guarantee no network and no lockfile drift.
- The compiler records content hashes of every input in the module header.
- Builds are byte-for-byte reproducible for the same compiler version, source,
  features, and profile.

## CI example

```yaml
steps:
  - run: darm fmt --check
  - run: darm check --locked --frozen
  - run: darm test --locked --frozen
  - run: darm build --release --locked --frozen
```

## Tooling stability

| Tool | Stability |
| --- | --- |
| `run`, `build`, `check`, `test`, `fmt`, `doc` | Stable |
| `new`, `init`, `add`, `remove`, `update`, `tree`, `vendor` | Stable |
| `lsp`, `publish` | Stable for the documented features |
| `run --watch`, `replay`, `reload --dry-run` | Experimental |

The `darm` binary follows semantic versioning. Scripts do not depend on the
tool; they depend on the language edition and bytecode format version.
