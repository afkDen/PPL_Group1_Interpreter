param(
    [string]$InputFile = 'examples/interpreter/complete.tfd',
    [string]$StdinFile = 'examples/interpreter/complete.stdin.txt',
    [string]$OutDir = 'demo-output',
    [string]$Compiler = $env:CC
)
function Invoke-TernfoldCaptured {
    param([string]$Exe, [string[]]$CliArgs, [string]$OutFile, [string]$ErrFile)
    $quoted = @($CliArgs | ForEach-Object { '"' + ($_ -replace '\\+$', '$0$0' -replace '"', '\"') + '"' }) -join ' '
    $p = Start-Process -FilePath $Exe -ArgumentList $quoted -RedirectStandardOutput $OutFile -RedirectStandardError $ErrFile -NoNewWindow -Wait -PassThru
    return $p.ExitCode
}

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
Push-Location $projectRoot
try {
    & (Join-Path $PSScriptRoot 'build.ps1') build -Compiler $Compiler
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    $cli = Join-Path $projectRoot 'build/ternfold.exe'
    $gui = Join-Path $projectRoot 'build/ternfold-gui.exe'
    $out = if ([IO.Path]::IsPathRooted($OutDir)) { $OutDir } else { Join-Path $projectRoot $OutDir }
    New-Item -ItemType Directory -Force -Path $out | Out-Null

    $traceFile = Join-Path $out 'exec.tfdtrace'
    if (Test-Path -LiteralPath $traceFile) { Remove-Item -Force -LiteralPath $traceFile }
    if (Test-Path -LiteralPath "$traceFile.origins") { Remove-Item -Force -LiteralPath "$traceFile.origins" }

    Write-Output "=== Step 1: Run Program ($InputFile) + Record Execution Trace ==="
    if ($StdinFile -and (Test-Path -LiteralPath $StdinFile)) {
        $runRc = Invoke-TernfoldCaptured $cli @('run', $InputFile, '--stdin-file', $StdinFile, '--trace', $traceFile) (Join-Path $out 'run-output.txt') (Join-Path $out 'run-diagnostics.txt')
    } else {
        $runRc = Invoke-TernfoldCaptured $cli @('run', $InputFile, '--trace', $traceFile) (Join-Path $out 'run-output.txt') (Join-Path $out 'run-diagnostics.txt')
    }
    if (Test-Path -LiteralPath $traceFile) {
        [void](Invoke-TernfoldCaptured $cli @('replay', $traceFile) (Join-Path $out 'exec-replay.txt') (Join-Path $out 'replay-diagnostics.txt'))
    }

    Write-Output "=== Step 2: Visual Traversals (DFA, AST Tree, Semantic DAG, Core IR) ==="
    [void](Invoke-TernfoldCaptured $cli @('tokens', $InputFile, '--trace-dfa') (Join-Path $out 'tokens.txt') (Join-Path $out 'dfa-trace.txt'))
    [void](Invoke-TernfoldCaptured $cli @('ast', $InputFile, '--tree') (Join-Path $out 'ast-tree.txt') (Join-Path $out 'ast-diagnostics.txt'))
    [void](Invoke-TernfoldCaptured $cli @('semantic', $InputFile, '--semantic-table', $out, '--trace-semantic') (Join-Path $out 'semantic-trace.txt') (Join-Path $out 'semantic-diagnostics.txt'))
    [void](Invoke-TernfoldCaptured $cli @('core', $InputFile) (Join-Path $out 'core-ir.txt') (Join-Path $out 'core-diagnostics.txt'))

    Write-Output "=== Step 3: Rubric Criteria Suite & Fault Rollback ==="
    [void](Invoke-TernfoldCaptured $cli @('run', 'examples/interpreter/modules/main.tfd') (Join-Path $out 'modules-output.txt') (Join-Path $out 'modules-diagnostics.txt'))
    [void](Invoke-TernfoldCaptured $cli @('run', 'examples/interpreter/input-output.tfd', '--stdin-file', 'examples/interpreter/input-output.stdin.txt') (Join-Path $out 'io-output.txt') (Join-Path $out 'io-diagnostics.txt'))
    [void](Invoke-TernfoldCaptured $cli @('run', 'examples/interpreter/assignments-and-machines.tfd') (Join-Path $out 'machine-output.txt') (Join-Path $out 'machine-diagnostics.txt'))
    [void](Invoke-TernfoldCaptured $cli @('run', 'examples/interpreter/conditions.tfd') (Join-Path $out 'conditions-output.txt') (Join-Path $out 'conditions-diagnostics.txt'))
    [void](Invoke-TernfoldCaptured $cli @('run', 'examples/interpreter/loops.tfd') (Join-Path $out 'loops-output.txt') (Join-Path $out 'loops-diagnostics.txt'))
    [void](Invoke-TernfoldCaptured $cli @('run', 'examples/interpreter/declarations.tfd') (Join-Path $out 'declarations-output.txt') (Join-Path $out 'declarations-diagnostics.txt'))
    $faultRc = Invoke-TernfoldCaptured $cli @('run', 'examples/interpreter/runtime-faults.tfd') (Join-Path $out 'fault-stdout.txt') (Join-Path $out 'fault-diagnostics.txt')
    if ($faultRc -ne 3) { throw "Expected exit 3 on runtime-faults.tfd, got $faultRc" }

    if (Test-Path -LiteralPath $gui) {
        $guiProc = Start-Process -FilePath $gui -ArgumentList '--self-test' -Wait -PassThru
        if ($guiProc.ExitCode -ne 0) { throw "GUI self-test failed with $($guiProc.ExitCode)" }
    }

    Write-Output "Demo complete. Outputs written to: $out"
    exit $runRc
} finally { Pop-Location }
