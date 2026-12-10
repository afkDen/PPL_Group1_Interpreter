# Professor demo guide and defense Q&A

Recommended 4-minute defense flow covering the Interpreter rubric and Final Project Requirements.

## 1. Launch GUI (`Presence of GUI`)

- From the USB bundle root, double-click `Run-GUI.cmd` (or run `./build/ternfold-gui.exe` from the built repository).
- Select `Complete Showcase (complete.tfd)` and click `Run` to show `stdout` and return list output (`Ada: 29`, `adjusted=48:2`).
- Click `DFA Trace`, `AST Tree`, `Semantic`, `Core IR`, and `Exec Trace` in sequence to display all compiler and runtime traversals live.
- Select `Runtime Fault Handling (R002)` and click `Run` to show clean exit code `3`, zero leaked stdout before the division by zero on line 3, and `error[R002]`.

## 2. Verify all 7 rubric criteria via CLI

Run the one-command demo (`./scripts/run-interpreter-demo.ps1` on Windows or `sh scripts/run-interpreter-demo.sh` on macOS/Linux) or open the bundle outputs:
1. Input & Output Statements: `examples/interpreter/input-output.tfd`
2. Assignment & Machine State: `examples/interpreter/assignments-and-machines.tfd`
3. Condition Statements (`if/else` & `match`): `examples/interpreter/conditions.tfd`
4. Iterative Statements (`for`, `range`, `fold`): `examples/interpreter/loops.tfd`
5. Declarations (`record`, `enum`, recursive `fn`): `examples/interpreter/declarations.tfd`
6. Multi-file Modules: `examples/interpreter/modules/main.tfd`

## 3. Defense Q&A reference

| Question | Direct answer grounded in code |
|---|---|
| Why can `ternfold-gui.exe` run from a USB drive without installing runtime DLLs? | `src/gui_win32.c` is pure ISO C17 Win32 linked only against `USER32.dll`, `GDI32.dll`, `comdlg32.dll`, and standard UCRT. It resolves `ternfold.exe` relative to `GetModuleFileNameW` and uses `CreateProcessW` with quoted argv. |
| Why does `output` not leak partial lines when a fault occurs later in `main`? | `src/execution/host_io.c` stages `output` lines in memory and flushes them only after `main` returns normally. On `R002`, `driver_run.c` discards staged stdout and exits `3`. |
| Does the interpreter execute the AST directly? | No. Source lowers through `tf_core_lower` into `TfCoreProgram`, must pass `tf_core_verify`, and runs only as verified Core (`TfVerifiedCore`) in `src/execution/interpreter.c`. |
| How do you know Core interpreter and compiled C17 agree? | `tests/test_differential.c` runs `44` paired programs through both the Core interpreter and the generated ISO C17 native executable (`ternfold emit-c` / `build`) and compares outputs, exit codes, and traces (`43` trace pairs). |
