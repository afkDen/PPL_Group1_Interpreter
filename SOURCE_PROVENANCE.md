# Source provenance and project continuity

## Related Ternfold repositories

| Repository | Role | Reference checkpoint |
|---|---|---|
| [afkDen/PPL_Group1_LexicalAnalyzer](https://github.com/afkDen/PPL_Group1_LexicalAnalyzer) | Standalone Lexical Analyzer (`Symbol Table.txt`, 215-state trie DFA) | Release `lexical-submission-clean-2026-10-30`, commit `d4447034f3c0ef7de404a424dedc929843b4650` |
| [afkDen/PPL_Group1_SyntaxAnalyzer](https://github.com/afkDen/PPL_Group1_SyntaxAnalyzer) | Standalone Syntax Analyzer (`ternfold-symbol-table` v1 reader, parser, DFA/AST visual trace) | Release `syntax-submission-2026-11-27`, commit `4edfc2b0f4d163d8ce1f4eaeb66b4f4539ce2e63` |
| [afkDen/PPL_Group1_SemanticAnalyzer](https://github.com/afkDen/PPL_Group1_SemanticAnalyzer) | Standalone Semantic Analyzer (`check-table`, `W201`, before/after `Semantic Symbol Table.txt`) | Release `semantic-submission-2026-12-11` |
| [afkDen/PPL_Group1_Interpreter](https://github.com/afkDen/PPL_Group1_Interpreter) | Standalone Interpreter & Final Project Deliverable (Core IR, Interpreter, REPL, C17 backend, Win32 GUI, `FINAL_DOCUMENT.md`) | This repository (`COSC 303`, `BSCS 3-2`, Group 1) |
| [afkDen/ternfold](https://github.com/afkDen/ternfold) | Upstream Ternfold 0.2.1 ISO C17 implementation | Public release `v0.2.1` (`27a7b91300787704860c2caa653815ca450f81c9`), local `c17-foundation` (`fc54ce151b7ce31c713c0279a77639d4810aaa40`) |

All upstream repositories remain unmodified.

## Interpreter deliverable additions

- Added `src/gui_win32.c` (`ternfold-gui.exe`): native Win32 C17 desktop workbench with safe `CreateProcessW` argv quoting, one-click stage visualizers, and `--self-test`.
- Added `examples/interpreter/*` covering Criteria 1-7 (`input-output`, `assignments-and-machines`, `conditions`, `loops`, `declarations`, multi-file `modules/`, `complete.tfd`, and `runtime-faults.tfd`).
- Added `tests/test_interpreter_coursework.c` and updated `scripts/course_audit.c` and `tools/tfdev.c` (`interpreter-check` / `interpreter-sanitize`).
- Added `FINAL_DOCUMENT.md`, `RUBRIC.md`, `VISUAL_TRAVERSALS.md`, `docs/interpreter/*`, USB-portable `Run-GUI.cmd` / `Run-Windows.cmd` / `Run-Mac.command`, and `.github/workflows/interpreter-ci.yml`.
- Adapted `src/backend/native_build.c` (`!(exited && errno == EPERM)` and bounded POSIX `remove_stage_tree`) so macOS XNU `kill(-pid, SIGKILL)` on exited zombies and sanitizer `.dSYM` bundle directories in staging clean up reliably.

## SHA-256 verification anchors (selected core files)

| File | SHA-256 |
|---|---|
| `src/source_manager.c` | `121a0d2780caffa9b480307e8b32a7eb2ddec3f20c87c975579945502ab1389e` |
| `src/resolve.c` | `3e633ab24e7e1b26346c10899a4d08c7a1a77b6ad9efa86afd4a09b2b11a6d39` |
| `src/check.c` | `3df95474cf5ad141faab1ccd3c95522c32387ea97676cccef5c553b07a085f35` |
| `src/core/lower.c` | `549d8bc648f5a03c3885fb0693fcc3ecbc53ca52e1f8ae3e8cdc07371afadf9f` |
| `src/core/verify.c` | `5e6c1be4271e49ec6f368fce00eb2aea61f9cb8db4c7bd74c9eeb82747a997cc` |
| `src/execution/interpreter.c` | `3d34b088680292b46e4f0e40183f6e9daadacc5fc9964fcf9134e459dcfbc439` |
| `src/execution/trace.c` | `75977bf0a2c552c15b60c83538e24921acf9f03d36d882c511b97056641d6821` |
| `src/gui_win32.c` | `b5240fc332beb9556035dda007cea733e1573bb06a663b292f1dd5e3d50e8d2d` |
| `runtime/src/ternfold_rt.c` | `fb8bf491cfb7d797ae3c6b3a1589ff7bade5f17715c00d8c69d3ca231ea473c8` |
| `src/compiler_main.c` | `88971b49f0f4930b5018d890801c61cf347e1b085efe90cb52844bdcfe133c25` |
