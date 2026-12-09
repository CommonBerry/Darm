# Darm

Darm is a statically typed, embeddable programming language designed for game
and engine development. Its intended runtime is a bytecode virtual machine
controlled by a host application through a stable C API, with explicit
capabilities, resource limits, and no ambient global state.

> **Status:** v0.1 design preview. The normative language design is documented
> in [`docs/en/`](docs/en/index.md), but the compiler, virtual machine, standard
> library, and C API are not implemented yet.

## Design goals

- **Embeddable:** the host owns the runtime state, limits, and lifecycle.
- **Safe:** ownership and aliasing are checked, with no garbage collector and
  no user `unsafe` blocks in v0.1.
- **Predictable:** static types, deterministic destruction, and explicit
  allocation and concurrency costs.

## Current implementation

| Area | Status |
| --- | --- |
| CMake project and presets | Available |
| Catch2/CTest test infrastructure | Available |
| CLI version, help, and command registry | Available; commands are stubs |
| Lexer, parser, type checker | Not implemented |
| Bytecode compiler and virtual machine | Not implemented |
| Standard library and embedding C API | Not implemented |

The current `darm` binary recognizes the commands documented in
[`docs/en/14-tooling.md`](docs/en/14-tooling.md), plus `fix` for edition
migrations. Each command reports that it is not implemented.

## Requirements

- CMake 3.25 or newer
- Ninja, used by the default presets
- GCC 13+ or Clang 16+ on Linux
- Clang 16+ on macOS
- MSVC 19.40+ on Windows
- Git and network access during the first configure, to fetch the pinned
  Catch2 test dependency

## Build and test

```console
git clone https://github.com/CommonBerry/Darm.git
cd Darm
cmake --preset=default
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The default build produces:

- `build/src/darm` — the CLI executable;
- `build/src/libdarm.a` — the static library;
- `build/tests/darm_test` — the Catch2 test runner.

On Windows, the executable uses the `.exe` extension.

To configure without tests, add `-DBUILD_TESTING=OFF` to the configure
command.

## Development checks

Install LLVM 23.x `clang-format` and `clang-tidy`, then run:

```console
cmake --build build --target format-check
cmake --build build --target lint
ctest --test-dir build --output-on-failure
```

Use `cmake --build build --target format` to apply clang-format to project
C++ sources. Fetched dependencies and generated files are excluded from these
checks. CI pins `clang-format` 23.1.5 and `clang-tidy` 23.1.6 so formatting
and lint results remain reproducible.

## CLI skeleton

```console
$ ./build/src/darm --version
darm 0.1.0
$ ./build/src/darm --help
Usage: darm <command> [options] [arguments]
...
```

Known commands currently exit with status 1 after reporting that they are not
implemented. Unknown commands and options are usage errors and exit with
status 2.

## CMake presets

| Preset | Build type | Directory | Purpose |
| --- | --- | --- | --- |
| `default` | Debug | `build/` | Local development |
| `debug` | Debug | `build-debug/` | Separate debug tree |
| `release` | Release | `build-release/` | Optimized local build |
| `ci` | Release + sanitizers | `build-ci/` | Linux/macOS sanitizer build |
| `windows-msvc` | Visual Studio 2022 | `build-windows-msvc/` | Windows/MSVC builds |

The `ci` preset requires a compiler toolchain with AddressSanitizer and
UndefinedBehaviorSanitizer runtime support.

## Repository layout

```text
Darm/
├── CMakeLists.txt
├── CMakePresets.json
├── cmake/                 # Shared build helpers
├── docs/en/               # Normative language specification
├── include/darm/          # Public headers
├── src/                   # Library and CLI implementation
├── tests/                 # Unit, CLI, and future integration tests
├── AGENTS.md              # Agent and developer working agreement
├── STATE.md               # Current state and decision log
└── TODO.md                # Roadmap from bootstrap to Beta
```

## Specifications and roadmap

- [Language reference](docs/en/index.md)
- [Project charter](docs/en/00-project-charter.md)
- [Tooling behavior](docs/en/14-tooling.md)
- [Embedding and C API](docs/en/15-embedding.md)
- [Roadmap](TODO.md)

## License

Darm is licensed under the [MIT License](LICENSE).
