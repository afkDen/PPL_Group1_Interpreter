# Changelog

## 2026-12-11 (`interpreter-submission-2026-12-11`)

- Created standalone Ternfold C17 Interpreter and Final Project repository (`COSC 303`, BSCS 3-2, Group 1).
- Added native Win32 C17 workbench (`src/gui_win32.c` -> `ternfold-gui.exe`) with safe `CreateProcessW` argv invocation, one-click stage visualizations, and `--self-test`.
- Added sample programs in `examples/interpreter/` covering Criteria 1-7 (`input`, `output`, `let`/`machine` `next`, `if`/`match`, `for`/`fold`, `record`/`enum`/`fn`, multi-file `modules/`, and `R002` runtime fault rollback).
- Added consolidated 4-phase [`FINAL_DOCUMENT.md`](FINAL_DOCUMENT.md), [`RUBRIC.md`](RUBRIC.md), USB-portable launchers (`Run-GUI.cmd`, `Run-Windows.cmd`, `Run-Mac.command`), and multi-OS CI (`.github/workflows/interpreter-ci.yml`).
