# Interpreter and final project rubric (`COSC 303`, BSCS 3-2, Group 1)

This checklist maps the repository verbatim against the authoritative grading sheet (`INTERPRETER`, `DOCUMENT`, and `Final Project Requirements`).

## Interpreter (100 points)

| # | Criteria (verbatim) | Weight | Status and implementation evidence | Sample fixture / test |
|---:|---|---:|---|---|
| 1 | `Input Statement` | `10` | `input ident: Text from stdin;` staged through `src/execution/host_io.c` and `driver_run.c` (`--stdin-file` or live stdin). | [`examples/interpreter/input-output.tfd`](examples/interpreter/input-output.tfd), [`tests/test_interpreter_coursework.c`](tests/test_interpreter_coursework.c) |
| 2 | `Output Statement` | `10` | `output expr to stdout;` buffers stdout lines in `host_io.c` and flushes only on fault-free completion. | [`examples/interpreter/input-output.tfd`](examples/interpreter/input-output.tfd), [`examples/interpreter/runtime-faults.tfd`](examples/interpreter/runtime-faults.tfd) |
| 3 | `Assignment Statement` | `15` | Immutable `let` bindings and deterministic `machine` `next` state transitions with snapshot retention and ordered `guard`/`emit` evaluation. | [`examples/interpreter/assignments-and-machines.tfd`](examples/interpreter/assignments-and-machines.tfd) |
| 4 | `Condition Statement` | `15` | `if / else` conditional branching and exhaustive decision-tree `match` expressions lowered through `src/core/lower_match.c`. | [`examples/interpreter/conditions.tfd`](examples/interpreter/conditions.tfd) |
| 5 | `Iterative Statement` | `15` | Pure `for ident in list { ... }` list comprehensions, nested `for`, `range`, `map`, and `fold` evaluated over immutable sequences. | [`examples/interpreter/loops.tfd`](examples/interpreter/loops.tfd) |
| 6 | `Declaration Statement` | `15` | Top-level `record`, `enum`, `machine`, and recursive/higher-order `fn` bindings lowered to verified Core SSA IR. | [`examples/interpreter/declarations.tfd`](examples/interpreter/declarations.tfd) |
| 7 | `Modules` | `20` | Static cross-file `import "path.tfd" as alias;` resolution, namespace qualification (`alias::Symbol`), and cycle detection (`E205`). | [`examples/interpreter/modules/main.tfd`](examples/interpreter/modules/main.tfd), [`examples/interpreter/complete.tfd`](examples/interpreter/complete.tfd) |
| - | `Total` | `100` | Full `run`, `replay`, `core`, `repl`, C17 native backend, and `ternfold-gui.exe` verified across multi-OS CI. | `VERIFICATION.md`, `tests/test_interpreter_coursework.c` |

## Document table

| Phase | Score-sheet row (verbatim) | Artifact in this repository |
|---|---|---|
| Phase 1 | `lex` | Consolidated Section 1 of [`FINAL_DOCUMENT.md`](FINAL_DOCUMENT.md) (`docs/automata.md`, `Symbol Table.txt`) |
| Phase 2 | `syntax` | Consolidated Section 2 of [`FINAL_DOCUMENT.md`](FINAL_DOCUMENT.md) (`docs/grammar.md`, `docs/parser.md`) |
| Phase 3 | `semantic` | Consolidated Section 3 of [`FINAL_DOCUMENT.md`](FINAL_DOCUMENT.md) (`src/semantic_report.c`, `docs/type-system.md`) |
| Phase 4 | `interpreter` | Consolidated Section 4 of [`FINAL_DOCUMENT.md`](FINAL_DOCUMENT.md) (`docs/interpreter/`) |
| Summary | `total` | Consolidated ring-bound score sheet and end-to-end walkthrough in [`FINAL_DOCUMENT.md`](FINAL_DOCUMENT.md) |

## Final project requirements

| Requirement | Verbatim items | Implementation in this submission |
|---|---|---|
| `A. Presentation of documentation` | `Group documentation`, `Completeness`, `Coherence` | [`FINAL_DOCUMENT.md`](FINAL_DOCUMENT.md) plus `RUBRIC.md`, `CODE_WALKTHROUGH.md`, `VISUAL_TRAVERSALS.md`, `COMMANDS.md`, `PROFESSOR_DEMO_GUIDE.md`, and `docs/interpreter/*` shipped both in Git and at the root of the All-In-One ZIP. |
| `B. Completeness of Features` | `Presence of GUI`, `Sample Programs`, `Correctness of Execution` | Native Win32 C17 GUI ([`src/gui_win32.c`](src/gui_win32.c) -> `ternfold-gui.exe`), cross-platform CLI & REPL, 10 `.tfd` files in [`examples/interpreter/`](examples/interpreter/README.md) (`44/44` differential parity, interpreter & C17 runtime tests). |
| `C. Defense` | `Overall Understanding`, `Code Walkthrough`, `Demo`, `Q&A` | Live one-click GUI + USB-portable CLI launchers (`Run-GUI.cmd`, `Run-Windows.cmd`, `Run-Mac.command`), live custom `.tfd` test recipe ([`CUSTOM_DEMOS.md`](CUSTOM_DEMOS.md)), and structured defense script ([`PROFESSOR_DEMO_GUIDE.md`](PROFESSOR_DEMO_GUIDE.md)). |
