# Verification and reproduction

This log records build, sanitizer, Win32 GUI, demonstration, and archive verification commands executed directly on this repository (`COSC 303`, BSCS 3-2, Group 1).

## Verified environment

- Windows x64: `windows-2025`, LLVM-MinGW Clang `23.1.4` (`-std=c17 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow -fno-fast-math -ffp-contract=off`)
- Linux Ubuntu 24.04 x64: `ubuntu-24.04`, GCC/Clang (`interpreter-check`, `interpreter-sanitize`, `run-interpreter-demo.sh`)
- macOS 15 ARM64 and Intel x64: Apple Clang, `MACOSX_DEPLOYMENT_TARGET=15.0` (`interpreter-check`, `interpreter-sanitize`, All-In-One native payload checks)
- GUI binary (`ternfold-gui.exe`): compiled with `-mwindows -luser32 -lgdi32 -lcomdlg32 -lshell32`, verified with `--self-test` and `llvm-readobj --coff-imports`

## Observed local suite results (Windows x64, LLVM-MinGW Clang 23.1.4)

| Verification run | Exit code | Key observed counts and outputs |
|---|---:|---|
| `./scripts/build.ps1 environment` | `0` | Verified 64-bit pointers and IEEE-754 binary64 arithmetic |
| `./scripts/build.ps1 interpreter-check` | `0` | `Interpreter coursework audit`: `13` fixtures, `34` core files verified; `interpreter_coursework`: `1362` checks passed; `manifest`: `39/39` cases executed (`0` coverage failures); `Repository audit`: `411` checks, `0` failures |
| `./scripts/build.ps1 interpreter-sanitize` | `0` | ASan and UBSan clean; `interpreter_coursework`: `1421` checks passed; `differential`: `44` execution cases; `39/39` manifest cases; `Repository audit`: `411` checks, `0` failures |
| `./scripts/build.ps1 check` | `0` | Full lexer, parser, semantic, Core, interpreter, C17 backend, REPL, trace, optimization (`4540` checks), and `manifest` (`39/39` cases); `Repository audit`: `411` checks, `0` failures |
| `./scripts/build.ps1 sanitize` | `0` | Full suite under ASan and UBSan; `1421` `interpreter_coursework` checks; `39/39` manifest cases; `411` audit checks, `0` failures |
| `./scripts/run-interpreter-demo.ps1` | `0` | Emitted `run-output.txt`, `exec-replay.txt` (`Trace: 7 events, 1 invocations, complete`), `core-ir.txt`, `dfa-trace.txt`, `ast-tree.txt`, `semantic-trace.txt`, `modules-output.txt` (`module_total=85`), `fault-diagnostics.txt` (`error[R002]`, exit `3`), and `ternfold-gui.exe --self-test` (`exit 0`) |
| `llvm-readobj --coff-imports` on `ternfold-gui.exe` | `0` | Imports restricted to Windows system libraries (`USER32.dll`, `GDI32.dll`, `comdlg32.dll`, `KERNEL32.dll`, UCRT) |
| Custom live `.tfd` + `stdin` + `repl` test | `0` | Executed temporary multi-module `app.tfd` + `helper.tfd` (`run --stdin-file --trace`, `replay`, `core`, `repl` -> `42`) |

Multi-OS CI checks (Ubuntu 24.04 GCC/Clang, Windows 2025 LLVM-MinGW, macOS 15 ARM64 and Intel x64 Apple Clang, plus cross-platform All-In-One verification) run via `.github/workflows/interpreter-ci.yml`.

