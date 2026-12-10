param(
    [Parameter(Mandatory=$true)][string]$Zip,
    [Parameter(Mandatory=$true)][ValidatePattern('^[a-fA-F0-9]{64}$')][string]$SourceSha256,
    [string]$TempRoot = ''
)
$ErrorActionPreference = 'Stop'
$zipFull = (Resolve-Path -LiteralPath $Zip -ErrorAction Stop).Path
$expectedSrcSha = $SourceSha256.ToLowerInvariant()

if (Test-Path -LiteralPath "$zipFull.sha256" -PathType Leaf) {
    $expectedZipHash = ((Get-Content -LiteralPath "$zipFull.sha256").Trim() -split '\s+')[0].ToLowerInvariant()
    $actualZipHash = (Get-FileHash -Algorithm SHA256 -LiteralPath $zipFull).Hash.ToLowerInvariant()
    if ($expectedZipHash -cne $actualZipHash) { throw "All-In-One ZIP SHA-256 mismatch: $actualZipHash != $expectedZipHash" }
}

if (-not $TempRoot) {
    $TempRoot = Join-Path ([IO.Path]::GetTempPath()) ("tf-interp-allinone-win-" + [guid]::NewGuid().ToString('N').Substring(0, 8))
}
if (Test-Path -LiteralPath $TempRoot) { Remove-Item -Recurse -Force -LiteralPath $TempRoot }
New-Item -ItemType Directory -Force -Path $TempRoot | Out-Null

Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::ExtractToDirectory($zipFull, $TempRoot)

$rows = @(Get-Content -LiteralPath (Join-Path $TempRoot 'SHA256SUMS'))
foreach ($row in $rows) {
    if ($row -notmatch '^([a-f0-9]{64})  (.+)$') { throw "Malformed SHA256SUMS line: $row" }
    $p = Join-Path $TempRoot $Matches[2]
    if (-not (Test-Path -LiteralPath $p -PathType Leaf)) { throw "Missing bundled file: $($Matches[2])" }
    $h = (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToLowerInvariant()
    if ($h -cne $Matches[1]) { throw "Bundle checksum mismatch: $($Matches[2])" }
}
$origHash = (Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $TempRoot 'source-original.zip')).Hash.ToLowerInvariant()
if ($origHash -cne $expectedSrcSha) { throw "Bundled source-original.zip hash mismatch" }

foreach ($reqBin in @(
    'bin/windows-x64/ternfold.exe', 'bin/windows-x64/ternfold-gui.exe',
    'bin/macos-arm64/ternfold', 'bin/macos-x64/ternfold',
    'Run-GUI.cmd', 'Run-Mac.command', 'Run-Windows.cmd',
    'FINAL_DOCUMENT.md', 'samples/complete.tfd'
)) {
    if (-not (Test-Path -LiteralPath (Join-Path $TempRoot $reqBin) -PathType Leaf)) {
        throw "Missing required cross-platform USB entry: $reqBin"
    }
}

$savedPath = $env:PATH
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
Push-Location $TempRoot
try {
    cmd /d /c Run-Windows.cmd --batch
    if ($LASTEXITCODE -ne 0) { throw "Run-Windows.cmd --batch failed with exit $LASTEXITCODE" }
    cmd /d /c Run-GUI.cmd --self-test
    if ($LASTEXITCODE -ne 0) { throw "Run-GUI.cmd --self-test failed with exit $LASTEXITCODE" }

    $replayTxt = [IO.File]::ReadAllText((Join-Path $TempRoot 'demo-output/exec-replay.txt'))
    if ($replayTxt -notmatch 'Trace: 7 events, 1 invocations, complete') { throw 'Missing replay output.' }
    $modTxt = [IO.File]::ReadAllText((Join-Path $TempRoot 'demo-output/modules-output.txt'))
    if ($modTxt -notmatch 'module_total=85') { throw 'Missing module output.' }
    $faultDiag = [IO.File]::ReadAllText((Join-Path $TempRoot 'demo-output/fault-diagnostics.txt'))
    if ($faultDiag -notmatch 'error\[R002\]') { throw 'Missing R002 diagnostic.' }

    Copy-Item -LiteralPath 'samples/conditions.tfd' -Destination 'path with spaces.tfd'
    cmd /d /c Run-Windows.cmd "$TempRoot\path with spaces.tfd"
    if ($LASTEXITCODE -ne 0) { throw 'Run-Windows.cmd failed on path with spaces.' }
    $spOut = [IO.File]::ReadAllText((Join-Path $TempRoot 'demo-output/run-output.txt'))
    if ($spOut -notmatch 'proceed') { throw 'Unexpected run-output on space path.' }
} finally {
    Pop-Location
    $env:PATH = $savedPath
}

Write-Output "PASS: Windows verification of Interpreter All-In-One ZIP succeeded at $TempRoot"
