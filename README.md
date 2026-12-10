# Ternfold C17 Interpreter (`COSC 303: Programming Language Design`, BSCS 3-2, Group 1)

Pure ISO C17 implementation of the Ternfold Core IR compiler, deterministic bytecode/tree interpreter, interactive REPL, execution trace recorder/replayer, native C17 backend, and Win32 desktop workbench (`ternfold-gui.exe`).

## Quick start

- Consolidated 4-phase report (Lexical, Syntax, Semantic, Interpreter): [`FINAL_DOCUMENT.md`](FINAL_DOCUMENT.md)
- Rubric alignment (`INTERPRETER` 7 criteria, `DOCUMENT` score table, Final Project Requirements): [`RUBRIC.md`](RUBRIC.md)
- Visual stage inspections (`--trace-dfa`, `ast --tree`, `--trace-semantic`, `core`, `run --trace` + `replay`): [`VISUAL_TRAVERSALS.md`](VISUAL_TRAVERSALS.md)
- 3-step launch guide (GUI, CLI, USB flash drive): [`START_HERE.md`](START_HERE.md)
- Live defense script & Q&A: [`PROFESSOR_DEMO_GUIDE.md`](PROFESSOR_DEMO_GUIDE.md)

## Build and test

Windows x64 (LLVM-MinGW Clang):

```powershell
./scripts/build.ps1 environment -Compiler PATH_TO_CLANG
./scripts/build.ps1 interpreter-check -Compiler PATH_TO_CLANG
./scripts/build.ps1 interpreter-sanitize -Compiler PATH_TO_CLANG
./scripts/run-interpreter-demo.ps1 -Compiler PATH_TO_CLANG
./build/ternfold-gui.exe
```

POSIX (Ubuntu 24.04, macOS 15 ARM64 / Intel x64):

```sh
sh scripts/build.sh environment
sh scripts/build.sh interpreter-check
sh scripts/build.sh interpreter-sanitize
sh scripts/run-interpreter-demo.sh examples/interpreter/complete.tfd demo-output examples/interpreter/complete.stdin.txt
```

## Layout

| Directory | Contents |
|---|---|
| `src/core/`, `include/ternfold/core.h` | Core SSA lowering, strict structural verifier, checked optimizer, IR dump |
| `src/execution/`, `include/ternfold/interpreter.h`, `src/repl.h` | Interpreter evaluator, staged I/O, machine snapshot transitions, trace recorder, REPL |
| `src/backend/`, `runtime/` | Structured ISO C17 backend and standalone runtime library |
| `src/gui_win32.c` | Zero-dependency native Win32 C17 workbench (`ternfold-gui.exe`) |
| `examples/interpreter/` | Sample programs covering Criteria 1-7, multi-file modules, and `R002` fault safety |
| `tests/test_interpreter_coursework.c` | Automated CLI, replay, REPL, module, fault rollback, and Win32 GUI self-test |
