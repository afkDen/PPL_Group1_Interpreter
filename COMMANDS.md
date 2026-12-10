# Command reference

## Build and test gates

| Platform | Command | Purpose |
|---|---|---|
| Windows | `./scripts/build.ps1 environment -Compiler PATH_TO_CLANG` | Verify C17 toolchain, pointer width, and IEEE-754 support |
| Windows | `./scripts/build.ps1 interpreter-check -Compiler PATH_TO_CLANG` | Build `ternfold.exe`, `ternfold-gui.exe`, coursework audit, and interpreter/Core/REPL/runtime suite |
| Windows | `./scripts/build.ps1 interpreter-sanitize -Compiler PATH_TO_CLANG` | Run interpreter and runtime tests under ASan + UBSan |
| Windows | `./scripts/build.ps1 check -Compiler PATH_TO_CLANG` | Full repository suite (lexer, parser, semantic, Core, interpreter, C17 backend, all manifest examples) |
| Windows | `./scripts/build.ps1 sanitize -Compiler PATH_TO_CLANG` | Full repository suite under ASan + UBSan |
| POSIX | `sh scripts/build.sh interpreter-check` | Linux / macOS strict C17 interpreter suite |
| POSIX | `sh scripts/build.sh interpreter-sanitize` | Linux / macOS ASan + UBSan interpreter suite |

## Interpreter, REPL, backend, and GUI commands

```powershell
# Execute a program with stdin file
./build/ternfold.exe run examples/interpreter/complete.tfd --stdin-file examples/interpreter/complete.stdin.txt

# Record and inspect a chronological execution trace
./build/ternfold.exe run examples/interpreter/complete.tfd --stdin-file examples/interpreter/complete.stdin.txt --trace demo-output/exec.tfdtrace
./build/ternfold.exe replay demo-output/exec.tfdtrace

# Inspect Core SSA IR, lexical DFA, syntax AST tree, and semantic scope/schedule
./build/ternfold.exe core examples/interpreter/complete.tfd
./build/ternfold.exe tokens examples/interpreter/complete.tfd --trace-dfa
./build/ternfold.exe ast examples/interpreter/complete.tfd --tree
./build/ternfold.exe semantic examples/interpreter/complete.tfd --trace-semantic

# Interactive REPL
./build/ternfold.exe repl

# Emit standalone C17 source or compile native executable
./build/ternfold.exe emit-c examples/interpreter/complete.tfd -o demo-output/complete.c
./build/ternfold.exe build examples/interpreter/complete.tfd -o demo-output/complete_native.exe

# Windows GUI and headless CI smoke test
./build/ternfold-gui.exe
./build/ternfold-gui.exe --self-test
```

## Demonstration scripts

```powershell
./scripts/run-interpreter-demo.ps1 -Compiler PATH_TO_CLANG
```

```sh
sh scripts/run-interpreter-demo.sh examples/interpreter/complete.tfd demo-output examples/interpreter/complete.stdin.txt
```
