# STATE.md — Darm Project State

**Version:** 1.0
**Last updated:** 2026-12-09
**Current phase:** F0 — Bootstrap & Infrastructure (remote verification pending)
**Current action:** F0-A2 — Formatting, linting, and CI pipeline
**Last commit:** F0-A2 CI stabilization fix (see Git history)

---

## 1. Completed Actions

| Action | Title | Completed At | Commit |
|--------|-------|--------------|--------|
| F0-A1 | Repository layout and CMake configuration | 2026-12-08 | F0-A1 (this commit) |
| F0-A4 | Test infrastructure and first passing test | 2026-12-09 | F0-A4 (this commit) |
| F0-A3 | CLI skeleton and command dispatch | 2026-12-09 | F0-A3 (this commit) |
| F0-A5 | License headers and project metadata | 2026-12-09 | F0-A5 (this commit) |
| F0-A2 | Formatting, linting, and CI pipeline | 2026-12-09 | F0-A2 (this commit) |

---

## 2. Decision Log (ADRs)

| ID | Context | Decision | Consequence |
|----|---------|----------|-------------|
| ADR-001 | Build system choice | CMake + CMakePresets.json | Modern, cross-platform, IDE-friendly; presets for CI/local |
| ADR-002 | Dependency policy | Zero runtime deps (stdlib only); Catch2 v3 compiled test-only dependency via FetchContent | Runtime remains dependency-free; tests use a pinned external dependency |
| ADR-003 | Test framework | Catch2 v3 + CTest | Maintained test framework with automatic CTest discovery |
| ADR-004 | Target platforms | Linux (GCC 13+, Clang 16+), macOS (Clang 16+), Windows (MSVC 19.40+) | Tier 1 support for all major desktop platforms |
| ADR-005 | Git strategy | Remote configured; branch-per-phase (`phase/F<N>-<name>`) | Clean history; phases merged to `main` on completion |
| ADR-006 | CI system | GitHub Actions (matrix: Linux GCC/Clang, macOS, Windows MSVC) | Free for open source; native runners for all targets |
| ADR-007 | Governance language | English | Consistency with spec (`docs/en/`) |
| ADR-008 | `.local_todo.md` | Local (gitignored) | Only `STATE.md` is versioned for resumption |
| ADR-009 | License header | `// SPDX-License-Identifier: MIT` | Machine-readable, minimal |
| ADR-010 | C++ standard/flags | C++20, `-Wall -Wextra -Werror -Wpedantic` | Strict, portable, modern |
| ADR-011 | Formatter/linter | clang-format + clang-tidy (configs in repo) | Enforced style, catch bugs early |
| ADR-012 | Catch2 pin | Catch2 v3.16.1 at commit `5010924c4d8e912e64fd64a11819eecacf572c06` | Test builds are reproducible and insulated from branch movement |
| ADR-013 | CLI skeleton exit behavior | No arguments prints help (0); known stubs fail (1); unknown commands/options are usage errors (2) | Matches the documented exit-code taxonomy while the commands remain unimplemented |
| ADR-014 | CI quality scope | Format/lint on Linux; build/test matrix for Linux GCC/Clang, macOS Clang, and Windows MSVC; sanitizers on Linux | Keeps platform coverage broad without requiring identical LLVM installations on every runner |
| ADR-015 | Formatting reproducibility | GNU base with explicit `SpaceAfterTemplateKeyword` and `SpaceBeforeParens` settings | Prevents clang-format 18/23 default drift from producing different output |

---

## 3. Open Questions

| ID | Question | Status | Notes |
|----|----------|--------|-------|
| Q-001 | Directory layout details (src/ vs include/ vs lib/) | Resolved | `src/`, `include/darm/`, `tests/`, and `cmake/` |
| Q-002 | CMake target naming convention (`darm`, `darm_lib`, `darm_cli`?) | Resolved | `darm`, `darm_lib` (output `libdarm`), and `darm_test` |
| Q-003 | Version scheme for `darm` CLI (semver? edition-based?) | Resolved | Semantic versioning, initially 0.1.0 (docs/en/14-tooling.md) |
| Q-004 | Catch2 fetch method (FetchContent vs find_package) | Resolved | Catch2 v3 via pinned FetchContent, compiled only for tests |

---

## 4. Blockers

| ID | Blocker | Impact | Resolution |
|----|---------|--------|------------|
| — | None | — | — |

---

## 5. Build & Test Status

| Check | Status | Details |
|-------|--------|---------|
| CMake configure | Passed | `default`, `release`, and `ci` presets |
| Compilation | Passed | Debug and Release; `darm`, `darm_lib`, and `darm_test` built |
| Format check | Passed | GNU-based clang-format; `format-check` target passes |
| Lint | Passed | clang-tidy project checks pass; fetched dependencies excluded |
| Unit tests | Passed | CTest discovers and passes 11 tests in Debug and Release |
| CI pipeline | Remote verification pending | Linux quality, four-platform build/test matrix, and Linux sanitizers; first run identified clang-format version drift |
| Sanitizer build | Environment unavailable | Configure passed; local GCC link requires missing `libasan.so.8.0.0`; CI runner provides the runtime |

---

## 6. Next Action

**F1-A1 — Token types and basic lexer driver**

- Consult `docs/en/02-lexical-structure.md` and Appendix A before implementation
- Define token classes and source-location representation
- Add the lexer driver that reads UTF-8 input, normalizes line endings, and emits tokens
- Add spec-derived lexer tests and fixtures under `tests/fixtures/lexer/`

---

## 7. Git Status

- Remote: `origin` → `https://github.com/CommonBerry/Darm.git`
- Current branch: `phase/F0-bootstrap`
- Uncommitted changes: none after the F0-A2 commit

---

## 8. Notes for Resumption

- The specification in `docs/en/` is the normative reference — always consult it.
- Governance files (`AGENTS.md`, `TODO.md`, `STATE.md`) are the working contract.
- `.local_todo.md` is local (gitignored) and will be rewritten for each action.
- When resuming: read `STATE.md`, confirm current action, rewrite `.local_todo.md`, proceed.