# Start here: Ternfold C17 Interpreter (`COSC 303`, BSCS 3-2, Group 1)

## Path 1: Windows desktop GUI (`ternfold-gui.exe`)

From a release bundle or USB flash drive:

- Double-click `Run-GUI.cmd` at the bundle root to open the native Win32 C17 workbench, select any sample from the dropdown (`Complete Showcase`, `Modules`, `Input/Output`, `Assignment & Machine`, `Conditions`, `Loops`, `Declarations`, `Runtime Faults`), and click `Run`, `DFA Trace`, `AST Tree`, `Semantic`, `Core IR`, or `Exec Trace`.

From source on Windows x64:

```powershell
./scripts/build.ps1 build -Compiler PATH_TO_CLANG
./build/ternfold-gui.exe
```

## Path 2: One-command CLI demo & trace suite

Windows PowerShell:

```powershell
./scripts/build.ps1 interpreter-check -Compiler PATH_TO_CLANG
./scripts/run-interpreter-demo.ps1 -Compiler PATH_TO_CLANG
```

Linux or macOS:

```sh
sh scripts/build.sh interpreter-check
sh scripts/run-interpreter-demo.sh examples/interpreter/complete.tfd demo-output examples/interpreter/complete.stdin.txt
```

## Path 3: Interactive REPL & custom files

```powershell
./build/ternfold.exe repl
./build/ternfold.exe run my_program.tfd --trace my_run.tfdtrace
./build/ternfold.exe replay my_run.tfdtrace
```

See [`FINAL_DOCUMENT.md`](FINAL_DOCUMENT.md) for the consolidated four-phase report and [`CUSTOM_DEMOS.md`](CUSTOM_DEMOS.md) for testing custom files during defense.
