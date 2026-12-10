# Custom demos and defense tests

Run any new `.tfd` file during defense using either `ternfold-gui.exe` or the command line.

## 1. Custom program in `ternfold-gui.exe` (Windows)

1. Open `Run-GUI.cmd` (or `./build/ternfold-gui.exe`).
2. Paste or open a `.tfd` file, type any lines needed by `input ... from stdin;` in the bottom-left `Standard Input (stdin)` pane, and click `Run` or `Exec Trace`.
3. Click `DFA Trace`, `AST Tree`, `Semantic`, or `Core IR` at any time to inspect the intermediate compiler stages of your edited buffer.

## 2. Custom multi-module program on the CLI

Create `helper.tfd` and `app.tfd` in a temporary directory:

```text
// helper.tfd
pub fn discount(price: Int, pct: Int) -> Int {
    price - (price * pct div 100)
}
```

```text
// app.tfd
import "helper.tfd" as h;

machine Wallet(spend: Int) yields Int rejects Text {
    state cash: Int = 100;
    next cash = cash - spend;
    guard next.cash >= 0 else "insufficient balance";
    emit next.cash;
}

pub fn main() -> List[Text] {
    input buyer: Text from stdin;
    let total = h::discount(200, 15);
    let reply = match step(Wallet(), total) {
        Decision::Accept(w, _) => { buyer ++ " ok balance=" ++ int_text(w.cash) },
        Decision::Reject(_, err) => { buyer ++ " rejected: " ++ err }
    };
    output reply to stdout;
    [reply]
}
```

Run and trace:

```powershell
"Ada`n" | ./build/ternfold.exe run app.tfd
./build/ternfold.exe run app.tfd --stdin-file buyer.txt --trace app.tfdtrace
./build/ternfold.exe replay app.tfdtrace
```

## 3. Live REPL sanity check

```powershell
./build/ternfold.exe repl
```

Type expressions interactively, such as `let x = 6 * 7;`, then `x`, then `:quit`.
