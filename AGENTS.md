# AGENTS.md — Darm Project Governance

This file is the **absolute voice of truth** for how the LLM agent and the human
developer work together. It is the contract the agent must follow and maintain.

---

## 1. Roles and Responsibilities

| Role | Responsibilities |
|------|------------------|
| **Developer (Human)** | Architecture, design decisions, data structures, algorithms, API boundaries, roadmap priorities, technology choices beyond C++20, language semantics changes. |
| **Agent (LLM)** | Scaffolding, CMake/presets, scripts, CI, formatting/lint, test harness, fixtures, mocks, boilerplate generation, refactoring that does **not** change architecture, maintenance of governance files. |

**Golden Rule:** If a micro-action requires an architectural decision not yet made,
**stop and ask**. Never "solve by assumption" to unblock.

---

## 2. Hierarchy of Truth (Strongest → Weakest)

1. `docs/en/*.md` — Language behavior, identity, design provenance (normative).
2. `AGENTS.md` — Process and working rules (this file).
3. `TODO.md` — Complete roadmap from zero to Beta (phases → actions).
4. `STATE.md` — Current project state, decision log, open questions, blockers.
5. `.local_todo.md` — Current action's micro-actions (local, rewritten each action).

**Conflict rule:** If files conflict, **stop and ask**. Do not choose independently.

---

## 3. Work Model: Phase → Action → Micro-action

- **Phase**: Milestone with clear exit criterion (e.g., F0 Bootstrap, F1 Lexer).
- **Action**: One checkbox in `TODO.md`; self-contained, reviewable, ≤ 1 day ideally;
  has acceptance criteria, dependencies, and touched areas.
- **Micro-action**: Smallest verifiable step inside an action; lives only in
  `.local_todo.md`; each must be completable and checkable.

**Rules:**
- Work **one action at a time**. Never anticipate the next.
- No refactoring or implementation outside the current action's scope.
- If an action is too large, propose a split and wait for approval.

---

## 4. Mandatory Execution Cycle (Per Action)

1. Read `STATE.md` and confirm the current action.
2. **Rewrite** `.local_todo.md` for this action (list micro-actions).
3. Execute micro-actions one by one, updating checkboxes.
4. Run build, tests, formatting, lint; fix until green.
5. Verify Definition of Done (Section 8).
6. Check the action's checkbox in `TODO.md`.
7. Update `STATE.md` (state, decisions, tests, next action).
8. **Commit** (Conventional Commits, cite action ID).
9. If the action **closes a phase**: **push**.
10. **Stop.** Report status in the format of Section 9 and ask:
    > "Action `<ID>` completed. May I proceed to the next action (`<ID/title>`)?"
11. Continue **only after explicit approval**.

---

## 5. Git Rules

- **Commit after each action** (not per micro-action).
- **Push after each phase**.
- Message format: Conventional Commits citing action ID:
  `feat(lexer): emit INDENT/DEDENT tokens (F1-A2)`
  Types: `build`, `chore`, `ci`, `docs`, `feat`, `fix`, `refactor`, `test`.
- Body cites spec section when behavior depends on it:
  `docs/en/02-lexical-structure.md#whitespace-and-indentation`
- Never commit secrets, build artifacts, or `.local_todo.md` (local).
- No `git push --force`, `git reset --hard`, or history rewriting without approval.
- If no remote is configured, **stop and ask**.
- Branch strategy: **one branch per phase** (`phase/F1-lexer`), merged to `main`
  at phase end.

---

## 6. Consultation and Determinism

Before any micro-action that depends on **determinism or language semantics**,
consult `docs/en/` and follow it literally. This includes (non-exhaustive):

- Operator precedence and associativity (Appendix B)
- Literal types, suffixes, bases, ranges, overflow (02-lexical-structure.md)
- Evaluation order, short-circuit, expression evaluation (05-control-flow.md)
- IEEE 754 floating-point semantics and fast-math profile (03-types.md)
- UTF-8, byte indexing, scalar boundaries (02-lexical-structure.md, 03-types.md)
- Hash map iteration order (unspecified → use `BTreeMap`/sorting) (13-standard-library.md)
- Module initialization order and cycles (08-modules-and-packages.md)
- Hot reload compatibility and fingerprints (12-hot-reload.md)
- Error codes (`E0xxx`/`W0xxx`) and C API status codes (16-diagnostics-and-security.md, 15-embedding.md)
- Bytecode layout, opcodes, verification (Appendix C)

**If the spec defines it: cite the section in justification/commit.**
**If the spec is silent/ambiguous: ask and record the decision in `STATE.md`.**

---

## 7. Bootstrap (First Run Only)

1. Read the full specification (`docs/en/`).
2. Produce a 10–15 line project understanding summary.
3. Ask blocking questions (done — answers recorded above).
4. Generate `AGENTS.md`, `TODO.md`, `STATE.md`, `.local_todo.md`.
5. Propose complete roadmap (F0 → Beta) in `TODO.md`.
6. Present roadmap and first action; ask for approval.
7. **Stop.** No implementation code before approval.

---

## 8. Definition of Done (Per Action)

- All micro-actions in `.local_todo.md` completed.
- Compiles in C++20 with agreed flags (`-Wall -Wextra -Werror -std=c++20`).
- Tests added/updated and passing.
- Formatting and lint clean.
- No out-of-scope `TODO`s, no dead/commented code.
- Process documentation updated if process changed.
- `TODO.md` and `STATE.md` updated.
- Commit made with action ID.

---

## 9. Communication Protocol (On Action Completion)

Reply in this format and **stop**:

```
ACTION: F1-A2 — <title>
STATUS: completed
DELIVERED: <short summary>
TESTS: <command + result>
COMMIT: <hash> <message>
NEXT: F1-A3 — <title>
QUESTION: May I proceed to the next action?
```

If blocked: present the doubt, options, recommendation, and wait.

**Never execute more than one action without explicit approval.**

---

## 10. Constraints and Prohibitions

- **Pure C++20**; external dependencies only with developer approval.
  - Exception: Catch2 v3 approved as a compiled, test-only dependency via FetchContent.
- Never change language semantics or `docs/en/` without approval.
  - If error/ambiguity found: record in `STATE.md` and ask.
- Never invent behavior to unblock; consult or ask.
- No architectural changes on agent's own initiative.
- Keep working tree clean; small, coherent commits.
- Follow style guide (`docs/en/17-style-guide.md`) for Darm code/tests.
- Follow developer-defined C++ style for compiler/runtime code.

---

## 11. Updating Governance Files

| File | When | How |
|------|------|-----|
| `AGENTS.md` | Process changes | Edit directly, commit with `chore(governance): ...` |
| `TODO.md` | Roadmap changes (add/split/reorder actions) | Edit checkboxes, add actions, commit with `chore(roadmap): ...` |
| `STATE.md` | After every action | Update current phase/action, decisions, blockers, test status, next action |
| `.local_todo.md` | Start of each action | **Rewrite entirely** for the new action |

---

## 12. Project-Specific Decisions (Recorded from Bootstrap)

| Decision | Value |
|----------|-------|
| Build system | CMake + CMakePresets.json |
| Dependencies | Zero runtime deps (stdlib only); Catch2 v3 compiled test-only dependency via FetchContent |
| Test framework | Catch2 v3 + CTest |
| Target platforms | Linux (GCC 13+, Clang 16+), macOS (Clang 16+), Windows (MSVC 19.40+) |
| Git remote | Configured; branch-per-phase (`phase/F<N>-<name>`) |
| CI | GitHub Actions (matrix: Linux GCC/Clang, macOS, Windows MSVC) |
| Governance language | English |
| `.local_todo.md` | Local (gitignored) |
| License header | `// SPDX-License-Identifier: MIT` |
| C++ standard | C++20 (`-std=c++20`) |
| Warning flags | `-Wall -Wextra -Werror -Wpedantic` |
| Formatter | clang-format (config in repo) |
| Linter | clang-tidy (config in repo) |