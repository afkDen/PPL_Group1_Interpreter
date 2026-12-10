# Ternfold C17 Compiler & Interpreter - Final Consolidated Documentation

**Course:** `COSC 303: Programming Language Design` (BSCS 3-2, Group 1)  
**Standard:** ISO C17 (`-std=c17 -Wall -Wextra -Werror -pedantic -Wconversion -Wshadow`)  
**Repositories:**  
- Lexical Analyzer: `afkDen/PPL_Group1_LexicalAnalyzer` (`lexical-submission-clean-2026-10-30`)  
- Syntax Analyzer: `afkDen/PPL_Group1_SyntaxAnalyzer` (`syntax-submission-2026-11-27`)  
- Semantic Analyzer: `afkDen/PPL_Group1_SemanticAnalyzer` (`semantic-submission-2026-12-11`)  
- Interpreter & Final Project: `afkDen/PPL_Group1_Interpreter` (`interpreter-submission-2026-12-11`)  

This ring-bindable document consolidates all four compiler phases (`lex`, `syntax`, `semantic`, `interpreter`) into a single self-contained specification, walkthrough, and verification manual.

## Consolidated grading sheet alignment (`DOCUMENT` & `INTERPRETER`)

| Phase / Section | Grading item (verbatim) | Weight / Metric | Primary evidence in this submission |
|---|---|---:|---|
| `DOCUMENT` | `lex` | Printed / Review | Section 1 below, [`docs/automata.md`](docs/automata.md), `src/lexer.c`, `Symbol Table.txt` |
| `DOCUMENT` | `syntax` | Printed / Review | Section 2 below, [`docs/grammar.md`](docs/grammar.md), `src/parser.c`, `ast --tree` |
| `DOCUMENT` | `semantic` | Printed / Review | Section 3 below, [`docs/type-system.md`](docs/type-system.md), `src/semantic_report.c`, `--trace-semantic` |
| `DOCUMENT` | `interpreter` | Printed / Review | Section 4 below, [`docs/interpreter/ARCHITECTURE.md`](docs/interpreter/ARCHITECTURE.md), `src/execution/interpreter.c`, `ternfold-gui.exe` |
| `DOCUMENT` | `total` | Consolidated | Complete 4-phase report and end-to-end sample execution below |
| `INTERPRETER` | `1. Input Statement` | `10` | `input ident: Text from stdin;` (`examples/interpreter/input-output.tfd`) |
| `INTERPRETER` | `2. Output Statement` | `10` | `output expr to stdout;` (`examples/interpreter/input-output.tfd`, rollback in `runtime-faults.tfd`) |
| `INTERPRETER` | `3. Assignment Statement` | `15` | Immutable `let` and atomic `machine` `next` transitions (`examples/interpreter/assignments-and-machines.tfd`) |
| `INTERPRETER` | `4. Condition Statement` | `15` | `if / else` and exhaustive `match` (`examples/interpreter/conditions.tfd`) |
| `INTERPRETER` | `5. Iterative Statement` | `15` | `for ident in list { ... }`, nested `for`, `range`, `fold` (`examples/interpreter/loops.tfd`) |
| `INTERPRETER` | `6. Declaration Statement` | `15` | `record`, `enum`, `machine`, recursive `fn` (`examples/interpreter/declarations.tfd`) |
| `INTERPRETER` | `7. Modules` | `20` | Static cross-file `import "path.tfd" as alias;` (`examples/interpreter/modules/main.tfd`) |
| `INTERPRETER` | `Total` | `100` | Verified locally and in CI across Windows, Linux, and macOS |

---

## End-to-end architecture overview

```mermaid
flowchart LR
    SRC[.tfd Source] --> LEX[Phase 1: Lexer & Symbol Table]
    LEX --> SYN[Phase 2: Parser & AST]
    SYN --> SEM[Phase 3: Resolve, Types & Machine Plan]
    SEM --> CORE[Phase 4: Core SSA Lower + Verify]
    CORE --> EXEC[Interpreter & Trace Replay]
    CORE --> GUI[ternfold-gui.exe Desktop Workbench]
    CORE --> NAT[ISO C17 Backend emit-c / build]
```

Ternfold follows a strict compiler-to-Core pipeline: no phase shortcuts past typed Core, runtime faults never leak partial staged `output`, and every stage exposes a visual CLI trace (`--trace-dfa`, `ast --tree`, `--trace-semantic`, `core`, `run --trace` + `replay`).

---

## Section 1 (`lex`): Lexical analysis and finite automata

1. **Pure character transition scanner (`src/lexer.c`)**: `tf_lex` uses explicit character switches and a generated 215-state trie DFA (`include/ternfold/keywords_dfa.h` / `src/keywords_dfa.c` or character-class automata) without string comparison shortcuts (`strcmp`/`strncmp`/`strstr` are forbidden in `src/lexer.c` by `tools/audit.c`).
2. **Vocabulary**: recognizes Ternfold keywords, type names, reserved words, `7` arithmetic operators (`+`, `-`, `*`, `/`, `div`, `%`, `^`), `9` Boolean/relational operators (`==`, `!=`, `<`, `<=`, `>`, `>=`, `&&`, `||`, `!`), comments (`//`, nested `/* ... */`), strings with escapes, Unicode character literals, and finite decimal numbers.
3. **Lossless token exchange (`src/symbol_table.c`, `symbol-table.json`)**: exports `Symbol Table.txt` (columns for token class, lexeme, 1-based line/column spans, byte offsets, and `IDENTIFIER / unbound`) and version-1 JSON so syntax and semantic tools can consume tokens sequentially without calling `tf_lex` again.
4. **Visual DFA trace**: `ternfold tokens <file> --trace-dfa` prints character-by-character transitions and `DFA <name> FINAL ...` accepts.

---

## Section 2 (`syntax`): Syntax analysis, grammar, and error recovery

1. **Decoupled sequential intake (`src/symbol_table.c`)**: `parse-table symbol-table.json` reads one token at a time via `tf_symbol_table_next()` (`EOF`-bounded), preserving original `.tfd` paths and line/column diagnostics even if the `.tfd` source is moved or deleted afterward.
2. **Recursive-descent + Pratt parser (`src/parser.c`)**:
   - Top-level declarations: `import`, `record`, `enum`, `machine` (strict section order `state`, `next`, `guard`, `emit`), `fn` (`pub fn main() -> List[Text]` entry).
   - Precedence climbing: unary `-` / `!`, right-associative `^`, multiplicative `* / div %`, additive `+ - ++`, comparisons, `&&`, `||`.
3. **Syntax error recovery (`E110`)**: constructs `TF_AST_MISSING` placeholder nodes in `src/ast.c` so multiple syntax errors across functions are reported in one pass with exact 1-based `line:col` carets.
4. **Visual AST traversal**: `ternfold ast <file> --tree` prints indented parent-child parse trees plus a `Recovered Missing Tokens:` list when errors occur.

---

## Section 3 (`semantic`): Scope resolution, type checking, and machine planning

1. **One-to-one semantic rules (`src/resolve.c`, `src/typed_signatures.c`, `src/check.c`)**:
   - Name & module scope tree (`S1 <prelude>` -> module scopes -> declaration/block/arm/loop scopes), rejecting duplicates (`E202`), undeclared symbols (`E203`), import cycles (`E205`), and helper-function I/O (`E208`).
   - Exact finite types (`Int`, `Float`, `Bool`, `Text`, `Char`, `Unit`, `List[T]`, `Option[T]`, `Decision[...]`, `record`, `enum`, `machine`) using ISO C17 `<fenv.h>` IEEE-754 bounds (`E301`), type mismatches (`E302`), arity/record field mismatches (`E303`), and exhaustive `match` checks (`E310`) via `src/pattern_coverage.c`.
2. **Unused binding warnings (`W201`)**: `src/semantic_report.c` inspects identifier reference counts across scopes, skips intentional `_`-prefixed discards, emits non-blocking `warning[W201]` (exit `0`), and writes before/after enrichment tables (`Semantic Symbol Table.txt` and JSON).
3. **Machine plan scheduling (`src/machine_plan.c`)**: validates one writer per `state` cell (`E401`/`E402`), scans `next.cell` dependencies (`E404` on cycles), and produces a deterministic topological ready schedule in ASCII name order.
4. **Visual semantic traversal**: `ternfold semantic <file> --trace-semantic` prints the Scope Tree, Lexical-to-Semantic diff, and Machine Dependency/Schedule graph.

---

## Section 4 (`interpreter`): Verified Core, interpreter execution, modules, and Win32 GUI

1. **Verified Core SSA IR (`src/core/lower.c`, `verify.c`, `optimize.c`, `dump.c`)**:
   - Lowers validated functions, decision trees, and atomic `machine` transitions into typed Core instructions (`ternfold core <file>`).
   - Verifies operand types, scope lifetimes, and observation spans before running `tf_interpret_entry()`.
2. **Execution semantics & fault isolation (`src/execution/interpreter.c`, `host_io.c`, `scalars.c`)**:
   - Evaluates Criteria 1-7 (`input`, staged `output`, immutable `let` + atomic `machine` `next` swaps, `if/else` & `match`, `for` & `fold`, `record`/`enum`/`fn`, cross-file `import ... as ...`).
   - Checked integer/float operations detect division by zero and overflow (`R001`/`R002`), aborting with exit code `3` and discarding staged stdout so partial output never leaks (`examples/interpreter/runtime-faults.tfd`).
3. **Trace recording, replay, REPL, and C17 backend (`src/execution/trace.c`, `src/repl.c`, `src/backend/`)**:
   - `ternfold run ... --trace file.tfdtrace` + `ternfold replay file.tfdtrace` reconstruct exact chronological `begin`, `writer`, `guard`, `private-emission`, and `accept`/`reject` events mapped to source lines.
   - `ternfold repl` runs interactive expressions transactionally.
   - `ternfold emit-c` and `ternfold build` emit standalone C17 executables verified for differential parity (`test_differential`).
4. **Desktop GUI (`src/gui_win32.c` -> `ternfold-gui.exe`)**:
   - Zero-dependency Win32 workbench providing one-click `Run`, `DFA Trace`, `AST Tree`, `Semantic`, `Core IR`, and `Exec Trace` over the live source buffer and `stdin` box via quoted `CreateProcessW` arguments.

---

## Live demonstration and USB portability summary

- Windows desktop workbench: double-click `Run-GUI.cmd` from the USB / All-In-One root.
- Cross-platform CLI demos: run `Run-Windows.cmd` (Windows) or `Run-Mac.command` (macOS), or see [`COMMANDS.md`](COMMANDS.md) and [`PROFESSOR_DEMO_GUIDE.md`](PROFESSOR_DEMO_GUIDE.md).
- Automated quality assurance & CI results: see [`VERIFICATION.md`](VERIFICATION.md).
