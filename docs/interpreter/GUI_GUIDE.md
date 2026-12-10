# Native Win32 GUI guide (`ternfold-gui.exe`)

`src/gui_win32.c` compiles as a standalone Win32 C17 desktop workbench (`ternfold-gui.exe`) alongside the cross-platform CLI and REPL (`ternfold`).

## Design and runtime properties

- Zero external runtime dependencies: links only standard Windows system libraries (`USER32.dll`, `GDI32.dll`, `comdlg32.dll`, and UCRT via `-luser32 -lgdi32 -lcomdlg32 -lshell32`), verified with `llvm-readobj --coff-imports`.
- Safe process boundary: every action builds a wide Unicode command line with Win32 backslash/quote escaping and spawns adjacent `ternfold.exe` directly via `CreateProcessW` (never `cmd.exe` or shell string expansion).
- Dual path detection: automatically finds `ternfold.exe` and samples whether launched from a local `build/` folder or from a portable USB root containing `Run-GUI.cmd`, `bin/windows-x64/`, and `samples/`.
- Light-slate engineering layout: `Segoe UI` toolbar labels and `Consolas` monospace editor/stdin/output panes with clear status indicators (teal for exit code `0`, crimson for diagnostics/runtime faults).

## Controls

| Control | Underlying CLI action | What it inspects |
|---|---|---|
| Demo dropdown / `Open .tfd` | Loads sample `.tfd` and optional `.stdin.txt` | Criteria 1-7 programs, modules, or custom files |
| `Run` | `ternfold run <file> --stdin-file <tmp>` | Program `stdout`, `List[Text]` result, or fault code |
| `DFA Trace` | `ternfold tokens <file> --trace-dfa` | Lexer trie-DFA state transitions |
| `AST Tree` | `ternfold ast <file> --tree` | Parser AST hierarchy and any recovered missing nodes |
| `Semantic` | `ternfold semantic <file> --trace-semantic` | Scope tree, type enrichment, and machine schedule |
| `Core IR` | `ternfold core <file>` | Verified SSA Core functions and span mappings |
| `Exec Trace` | `ternfold run --trace` + `ternfold replay` | Program output plus chronological step/writer/guard trace |
| `Save Output` | Standard Win32 save dialog | Writes current right-pane output/trace to `.txt` |
| `--self-test` | CLI flag used in CI and test gates | Verifies argv quoting, window class registration, and `ternfold.exe --help` probe |
