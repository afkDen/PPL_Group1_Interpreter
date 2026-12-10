# Contributing

1. Target strict ISO C17 (`-std=c17 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow`) across Windows (`x86_64`), Linux (`ubuntu-24.04`), and macOS (`arm64` / `x86_64`).
2. Keep `src/gui_win32.c` free of non-system DLL dependencies and verify `llvm-readobj --coff-imports` after edits.
3. Run `./scripts/build.ps1 interpreter-check`, `interpreter-sanitize`, `check`, and `sanitize` (or POSIX `sh scripts/build.sh ...`) before submitting changes.
