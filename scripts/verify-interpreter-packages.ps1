param(
    [Parameter(Mandatory=$true)][string]$ReleaseDir,
    [Parameter(Mandatory=$true)][string]$Compiler,
    [string]$TempRoot = ''
)
$ErrorActionPreference = 'Stop'
$dir = (Resolve-Path -LiteralPath $ReleaseDir -ErrorAction Stop).Path
$cc = (Get-Command $Compiler -ErrorAction Stop).Source

$sourceZip = Join-Path $dir 'Ternfold_Interpreter_Source_2026-12-11.zip'
$winZip = Join-Path $dir 'Ternfold_Interpreter_Windows_x64_2026-12-11.zip'
foreach ($f in @($sourceZip, "$sourceZip.sha256", $winZip, "$winZip.sha256")) {
    if (-not (Test-Path -LiteralPath $f -PathType Leaf)) { throw "Missing package asset: $f" }
}

$expectedSrcHash = ((Get-Content -LiteralPath "$sourceZip.sha256").Trim() -split '\s+')[0].ToLowerInvariant()
$actualSrcHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $sourceZip).Hash.ToLowerInvariant()
if ($expectedSrcHash -cne $actualSrcHash) { throw "Source ZIP SHA-256 mismatch: $actualSrcHash != $expectedSrcHash" }

$expectedWinHash = ((Get-Content -LiteralPath "$winZip.sha256").Trim() -split '\s+')[0].ToLowerInvariant()
$actualWinHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $winZip).Hash.ToLowerInvariant()
if ($expectedWinHash -cne $actualWinHash) { throw "Windows ZIP SHA-256 mismatch: $actualWinHash != $expectedWinHash" }

if (-not $TempRoot) {
    $TempRoot = Join-Path ([IO.Path]::GetTempPath()) ("tf-interp-verify-" + [guid]::NewGuid().ToString('N').Substring(0, 8))
}
$srcExtract = Join-Path $TempRoot 'source-extract'
$winExtract = Join-Path $TempRoot 'win64-extract'
New-Item -ItemType Directory -Force -Path $srcExtract, $winExtract | Out-Null

Add-Type -AssemblyName System.IO.Compression.FileSystem
Write-Output "=== Verifying fresh extraction of Source ZIP into $srcExtract ==="
[IO.Compression.ZipFile]::ExtractToDirectory($sourceZip, $srcExtract)
Push-Location $srcExtract
try {
    & (Join-Path $srcExtract 'scripts/build.ps1') environment -Compiler $cc
    if ($LASTEXITCODE -ne 0) { throw 'Fresh source environment check failed.' }
    & (Join-Path $srcExtract 'scripts/build.ps1') interpreter-check -Compiler $cc
    if ($LASTEXITCODE -ne 0) { throw 'Fresh source interpreter-check gate failed.' }
    & (Join-Path $srcExtract 'scripts/build.ps1') interpreter-sanitize -Compiler $cc
    if ($LASTEXITCODE -ne 0) { throw 'Fresh source interpreter-sanitize gate failed.' }
    & (Join-Path $srcExtract 'scripts/run-interpreter-demo.ps1') -Compiler $cc
    if ($LASTEXITCODE -ne 0) { throw 'Fresh source interpreter demo script failed.' }
} finally { Pop-Location }

Write-Output "=== Verifying fresh extraction of Windows x64 ZIP into $winExtract ==="
[IO.Compression.ZipFile]::ExtractToDirectory($winZip, $winExtract)
$rows = @(Get-Content -LiteralPath (Join-Path $winExtract 'SHA256SUMS'))
foreach ($row in $rows) {
    if ($row -notmatch '^([a-f0-9]{64})  (.+)$') { throw "Malformed SHA256SUMS line: $row" }
    $path = Join-Path $winExtract $Matches[2]
    $h = (Get-FileHash -Algorithm SHA256 -LiteralPath $path).Hash.ToLowerInvariant()
    if ($h -cne $Matches[1]) { throw "Bundle checksum mismatch: $($Matches[2])" }
}
$bundledOrigHash = (Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $winExtract 'source-original.zip')).Hash.ToLowerInvariant()
if ($bundledOrigHash -cne $expectedSrcHash) { throw 'Bundled source-original.zip differs from source archive.' }

foreach ($rootReq in @('FINAL_DOCUMENT.md', 'Run-GUI.cmd', 'Run-Windows.cmd', 'samples/complete.tfd', 'bin/windows-x64/ternfold-gui.exe')) {
    if (-not (Test-Path -LiteralPath (Join-Path $winExtract $rootReq) -PathType Leaf)) {
        throw "Missing USB-portable bundle entry: $rootReq"
    }
}

$savedPath = $env:PATH
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
Push-Location $winExtract
try {
    cmd /d /c Run-Windows.cmd --batch
    if ($LASTEXITCODE -ne 0) { throw "Run-Windows.cmd --batch failed with exit $LASTEXITCODE under minimal PATH" }
    cmd /d /c Run-GUI.cmd --self-test
    if ($LASTEXITCODE -ne 0) { throw "Run-GUI.cmd --self-test failed with exit $LASTEXITCODE under minimal PATH" }

    foreach ($req in @(
        'demo-output/run-output.txt',
        'demo-output/exec-replay.txt',
        'demo-output/core-ir.txt',
        'demo-output/dfa-trace.txt',
        'demo-output/ast-tree.txt',
        'demo-output/semantic-trace.txt',
        'demo-output/modules-output.txt',
        'demo-output/fault-diagnostics.txt'
    )) {
        if (-not (Test-Path -LiteralPath $req -PathType Leaf)) { throw "Missing demo artifact: $req" }
    }
    $replayTxt = [IO.File]::ReadAllText((Join-Path $winExtract 'demo-output/exec-replay.txt'))
    if ($replayTxt -notmatch 'Trace: 7 events, 1 invocations, complete') { throw "Unexpected replay header: $replayTxt" }
    $faultDiag = [IO.File]::ReadAllText((Join-Path $winExtract 'demo-output/fault-diagnostics.txt'))
    if ($faultDiag -notmatch 'error\[R002\]') { throw 'Missing error[R002] in fault-diagnostics.txt.' }
} finally {
    Pop-Location
    $env:PATH = $savedPath
}

Write-Output "PASS: Both source and Windows x64 Interpreter archives verified cleanly at $TempRoot"
