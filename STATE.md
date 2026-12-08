# STATE.md — Darm Project State

**Version:** 1.0
**Last updated:** 2026-12-08
**Current phase:** F0 — Bootstrap & Infrastructure
**Current action:** F0-A1 — Repository layout and CMake configuration
**Last commit:** (none — initial state)

---

## 1. Completed Actions

| Action | Title | Completed At | Commit |
|--------|-------|--------------|--------|
| — | — | — | — |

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
| CMake configure | Not run | — |
| Compilation | Not run | — |
| Format check | Not run | — |
| Lint | Not run | — |
| Unit tests | Not run | — |
| CI pipeline | Not configured | — |

---

## 6. Next Action

**F0-A1 — Repository layout and CMake configuration**

- Create directory structure: `src/`, `include/darm/`, `tests/`, `cmake/`, `examples/`, `benches/`
- Write root `CMakeLists.txt` with targets: `darm` (CLI), `darm_lib` (compiler/VM), `darm_test` (test runner)
- Write `CMakePresets.json` for `default`, `release`, `debug`, `ci`, and `windows-msvc` presets
- Set C++20, strict warning flags, and optional supported sanitizers
- Defer Catch2 to F0-A4 and install rules to F14-A3

---

## 7. Git Status

- Remote: `origin` → `https://github.com/CommonBerry/Darm.git`
- Current branch: `phase/F0-bootstrap`
- Uncommitted changes: initial specification and governance baseline

---

## 8. Notes for Resumption

- The specification in `docs/en/` is the normative reference — always consult it.
- Governance files (`AGENTS.md`, `TODO.md`, `STATE.md`) are the working contract.
- `.local_todo.md` is local (gitignored) and will be rewritten for each action.
- When resuming: read `STATE.md`, confirm current action, rewrite `.local_todo.md`, proceed.