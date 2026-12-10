# Interpreter architecture

Ternfold compiles validated source files into verified Core SSA IR before executing a single instruction. The interpreter never evaluates raw tokens, untyped parse trees, or dynamic strings.

## End-to-end execution flow

```mermaid
flowchart LR
    SRC[Source files .tfd] --> LEX[tf_lex]
    LEX --> PARSE[tf_parse]
    PARSE --> RES[tf_resolve + module DAG]
    RES --> CHK[tf_signatures + tf_check]
    CHK --> MP[tf_machine_program_build]
    MP --> LOWER[tf_core_lower]
    LOWER --> VER[tf_core_verify]
    VER --> OPT[tf_core_optimize]
    OPT --> INTERP[tf_interpret_entry]
    OPT --> C17[tf_c_emit / build]
    INTERP --> TRACE[trace.tfdtrace + replay]
    INTERP --> STDOUT[staged main stdout + List Result]
```

## Core libraries and runtime boundary

| File | Responsibility |
|---|---|
| `src/core/lower.c`, `lower_types.c`, `lower_match.c`, `lower_constants.c` | Lower typed functions, decision trees, and machine sections into Core IR |
| `src/core/verify.c` | Verify every operand type, SSA dominance, block terminator, and observation tag before execution |
| `src/core/optimize.c` | Perform checked constant folding while keeping runtime fault semantics intact |
| `src/core/dump.c` | Print inspectable textual Core IR (`ternfold core`) |
| `src/execution/interpreter.c` | Interpret verified Core entry (`tf_interpret_entry`), expressions, closures, machines, and I/O staging |
| `src/execution/scalars.c`, `operations.c`, `builtins.c` | Checked 64-bit integer arithmetic, IEEE-754 `<fenv.h>` floating-point checks, and prelude builtins |
| `src/execution/host_io.c`, `driver_run.c` | Staged `stdin`/`stdout` transport for `pub fn main() -> List[Text]` |
| `src/execution/trace.c`, `trace_io.c`, `trace_artifact.c` | Deterministic execution trace recording (`--trace`) and offline verification/decoding (`replay`) |
| `src/repl.c`, `src/repl_input.c`, `src/execution/repl_value.c` | Persistent transactional REPL (`ternfold repl`) sharing the exact resolution and evaluation semantics |
| `src/gui_win32.c` | Native Win32 desktop workbench (`ternfold-gui.exe`) driving `ternfold.exe` via quoted `CreateProcessW` argv |
