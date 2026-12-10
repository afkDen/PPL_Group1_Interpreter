# Interpreter code walkthrough (`COSC 303`, BSCS 3-2, Group 1)

Use this map during live defense to walk directly to the C17 module backing each rubric row.

## Execution pipeline modules

| Source files | Responsibility | Key functions / types |
|---|---|---|
| `src/lexer.c`, `src/parser.c`, `src/resolve.c`, `src/check.c`, `src/machine_plan.c` | Lexical DFA, AST parse, module resolution, type checking, candidate schedule planning | `tf_lex`, `tf_parse`, `tf_resolve`, `tf_check`, `tf_machine_program_build` |
| `src/core/lower.c`, `lower_types.c`, `lower_constants.c`, `lower_match.c` | Lower typed AST, exhaustive `match` decision trees, and machines to Core SSA IR | `tf_core_lower`, `TfCoreProgram` |
| `src/core/verify.c` | Verify every operand type, SSA block edge, and trace span before any execution starts | `tf_core_verify`, `TfVerifiedCore` |
| `src/core/optimize.c`, `src/core/dump.c` | Fold checked pure constants and format Core IR for `ternfold core` | `tf_core_optimize`, `tf_core_dump` |
| `src/execution/interpreter.c`, `scalars.c`, `operations.c`, `builtins.c` | Execute verified Core blocks, machine atomic snapshot swaps, checked arithmetic, and prelude calls | `tf_interpret_entry`, `TfInterpreterResult`, `TfRuntimeFault` |
| `src/execution/host_io.c`, `driver_run.c` | Staged `stdin`/`stdout` transport for `pub fn main() -> List[Text]` and CLI execution | `tf_driver_run` |
| `src/execution/trace.c`, `trace_io.c`, `trace_value.c`, `trace_artifact.c` | Write binary `.tfdtrace` logs and replay verified events with companion source spans | `tf_trace_writer`, `tf_trace_replay` |
| `src/repl.c`, `src/repl_input.c`, `src/execution/repl_value.c` | Transactional REPL state, multi-line framing, and `:quit` command handling | `tf_repl` |
| `src/gui_win32.c` | Native Win32 desktop workbench calling adjacent `ternfold.exe` safely with `CreateProcessW` | `run_ternfold_captured`, `build_command_line_w`, `run_self_test` |

## Trace of a multi-module `run` command

1. `src/compiler_main.c` parses CLI flags (`--stdin-file`, `--trace`, `--root`) and passes the entry path to `src/execution/driver_run.c`.
2. `tf_resolve` loads the entry file plus any `import "file.tfd" as alias;` modules relative to the file directory (`E205` on cycles).
3. `tf_check` and `tf_machine_program_build` typecheck and schedule every `next` writer before `emit`/`guard` (`E401`-`E407`).
4. `tf_core_lower` + `tf_core_verify` build an immutable `TfVerifiedCore`.
5. `tf_interpret_entry` executes `main` with buffered stdout: any `output` waits until clean completion, so runtime faults (`R001`-`R003`) abort with exit `3` and zero leaked output.
