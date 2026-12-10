# Execution model and machine transitions

Ternfold separates immutable lexical bindings (`let`) from explicit transactional state updates (`machine`).

## Atomic state machine execution (Criterion 3)

1. A `machine` reads current state cells from an immutable input snapshot.
2. Candidate expressions (`next cell = expr;`) execute in deterministic topological order derived from `next.cell` read dependencies, breaking independent ready ties by ASCII cell name order.
3. All candidates finish before ordered `guard` checks run. The first false guard returns `Decision::Reject(old_snapshot, rejection_value)`.
4. Only when every guard passes does `step(...)` swap to `Decision::Accept(new_snapshot, emitted_list)`.
5. Under `run --trace <file>` and `replay <file>`, the interpreter logs every transition event (`begin`, `writer`, `guard`, `private-emission`, `accept` / `reject`, or `fault`) with exact byte offsets and companion source spans.

## Control flow, iteration, and declarations (Criteria 4, 5, and 6)

- Conditionals: `if cond { a } else { b }` evaluates `cond` once and requires both branches to agree in type; exhaustive `match` lowers decision trees in `src/core/lower_match.c`.
- Iteration: `for x in xs { body }` evaluates pure list comprehensions over immutable lists alongside `range`, `map`, and `fold` without shared mutable loop state.
- Declarations: `record`, `enum`, `machine`, and recursive/higher-order `fn` bindings lower directly to verified Core functions and algebraic value tags evaluated on an explicit runtime value stack (`src/execution/interpreter.c`).
