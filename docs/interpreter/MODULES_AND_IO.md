# Modules and staged I/O

## Multi-file module imports (Criterion 7)

Ternfold resolves relative imports statically during `tf_resolve` (`src/resolve.c`) and lowers all reachable modules into one verified Core unit:

- `import "pricing.tfd" as pricing;` loads `pricing.tfd` relative to the importing file (or under `--root`) and exposes `pub` types (`LineItem`, `Tier`) and functions (`line_subtotal`, `tier_bonus`) under namespace `pricing::`.
- Circular import chains are rejected with `E205` before Core lowering.
- Non-public definitions stay module-private and cannot be accessed across module boundaries (`E203` / `E207`).

Reference fixture: [`examples/interpreter/modules/main.tfd`](../../examples/interpreter/modules/main.tfd), importing [`pricing.tfd`](../../examples/interpreter/modules/pricing.tfd) and [`formatting.tfd`](../../examples/interpreter/modules/formatting.tfd).

## Staged input and output statements (Criteria 1 and 2)

```mermaid
sequenceDiagram
    participant CLI as CLI / Host Stdin
    participant Main as pub fn main()
    participant Stage as Staged Stdout Buffer
    participant Fault as Checked Evaluator
    CLI->>Main: input name: Text from stdin
    Main->>Stage: output line to stdout (buffered)
    alt All expressions and calls succeed
        Stage-->>CLI: Flush stdout lines, then List[Text] items
    else Runtime fault (R001-R003)
        Fault-->>CLI: Discard staged stdout, print error[R###] to stderr, exit 3
    end
```

1. `input` and `output` are restricted to root zero-parameter `pub fn main() -> List[Text]` (`E208` everywhere else, so helper functions remain pure).
2. `output` lines buffer in memory until `main` finishes cleanly without faulting.
3. As verified by [`examples/interpreter/runtime-faults.tfd`](../../examples/interpreter/runtime-faults.tfd), a runtime fault after an `output` statement emits nothing to `stdout`, prints `error[R002]` to `stderr`, and returns exit code `3`.
