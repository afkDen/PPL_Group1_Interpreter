# Interpreter sample programs

Each sample under `examples/interpreter/` maps directly to the `COSC 303` Interpreter grading sheet and executes through `ternfold run`, `ternfold core`, `ternfold replay`, `ternfold repl`, or `ternfold-gui.exe`.

| Program | Rubric criterion | Expected exit code | Notes |
|---|---|---:|---|
| `complete.tfd` (`complete.stdin.txt`) | All 7 criteria combined | `0` | Multi-module imports, `input`/`output`, `machine`, `match`, `for`, `record`, `enum`, `fn` |
| `input-output.tfd` (`input-output.stdin.txt`) | 1 & 2. Input & Output Statement | `0` | Reads two stdin lines and formats stdout + return output |
| `assignments-and-machines.tfd` | 3. Assignment Statement | `0` | Immutable `let` bindings and two atomic `machine` transitions via `next` |
| `conditions.tfd` | 4. Condition Statement | `0` | `if / else` and exhaustive `match` over `Signal` variants |
| `loops.tfd` | 5. Iterative Statement | `0` | `for ... in ...` list comprehensions, nested `for`, `range`, and `fold` |
| `declarations.tfd` | 6. Declaration Statement | `0` | Top-level `record`, `enum`, and recursive/helper `fn` declarations |
| `modules/main.tfd` | 7. Modules | `0` | Qualified imports from `modules/pricing.tfd` and `modules/formatting.tfd` |
| `runtime-faults.tfd` | Fault safety & clean rollback | `3` | Checked integer floor division by zero faults cleanly with `R002` and emits no partial stdout |
