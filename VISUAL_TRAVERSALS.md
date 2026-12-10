# Visually inspectable traversals across all compiler and interpreter stages

Every compiler and runtime stage in this repository exposes a pure ISO C17 command-line inspection mode and a one-click button inside the Windows workbench (`ternfold-gui.exe`).

```mermaid
flowchart TB
    IN[.tfd Source Files] --> DFA["1. Lexical DFA Trace (--trace-dfa)"]
    DFA --> AST["2. Syntax AST Tree (ast --tree)"]
    AST --> SEM["3. Semantic Scope, Diff & DAG (--trace-semantic)"]
    SEM --> CORE["4. Verified Core SSA IR (ternfold core)"]
    CORE --> EXEC["5. Execution Trace & Replay (run --trace + replay)"]
```

## 1. Lexical DFA traversal

```powershell
./build/ternfold.exe tokens examples/interpreter/complete.tfd --trace-dfa
./build/ternfold.exe tokens examples/interpreter/complete.tfd --dfa-summary
```

In `ternfold-gui.exe`: click `DFA Trace`. Displays every token's byte offsets, character state path across the 215-state trie DFA, and accepting terminal class (`DFA import FINAL`, `DFA next FINAL`, etc.).

## 2. Syntax AST hierarchy

```powershell
./build/ternfold.exe ast examples/interpreter/complete.tfd --tree
```

In `ternfold-gui.exe`: click `AST Tree`. Renders indented parent-child parse trees with `1:col..line:col` spans and highlights any `Recovered Missing Tokens:` on malformed inputs.

## 3. Semantic scope tree, enrichment diff, and machine schedule

```powershell
./build/ternfold.exe semantic examples/interpreter/complete.tfd --trace-semantic --semantic-table demo-output
```

In `ternfold-gui.exe`: click `Semantic`. Prints three sections:
1. Scope & Binding Tree (`S1 <prelude>` -> module scopes -> inner machine/function/match/for scopes, plus `WARNING W201` annotations where applicable).
2. Symbol Table Enrichment (`[IDENTIFIER / unbound]` -> concrete type, initializer/computed state, use count).
3. Machine Candidate Dependency & Schedule Graph (for example `Edge: next.base -> adjusted` and `ASCII Ready Schedule: base -> adjusted`).

## 4. Verified Core SSA IR dump

```powershell
./build/ternfold.exe core examples/interpreter/complete.tfd
```

In `ternfold-gui.exe`: click `Core IR`. Displays verified SSA basic blocks, typed operands, primitive signatures, and span indices (`span s1 source=...`) after `tf_core_verify` succeeds.

## 5. Chronological execution trace & replay

```powershell
./build/ternfold.exe run examples/interpreter/complete.tfd --stdin-file examples/interpreter/complete.stdin.txt --trace demo-output/exec.tfdtrace
./build/ternfold.exe replay demo-output/exec.tfdtrace
```

In `ternfold-gui.exe`: click `Exec Trace`. Runs the program, captures stdout and returned lines, and immediately replays the binary `.tfdtrace` artifact as numbered steps (`begin`, `writer`, `guard`, `private-emission`, `accept`/`reject`, or `fault`) paired with exact source line/column locations.
