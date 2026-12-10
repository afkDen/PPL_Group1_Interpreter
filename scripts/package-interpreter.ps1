param(
    [string]$Tag = 'interpreter-submission-2026-12-11',
    [string]$Compiler = $env:CC,
    [string]$OutDir = 'dist'
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
Push-Location $projectRoot
try {
    if (-not $Compiler) {
        foreach ($candidate in @('clang', 'gcc', 'cc')) {
            $found = Get-Command $candidate -ErrorAction SilentlyContinue
            if ($found) { $Compiler = $found.Source; break }
        }
    }
    if (-not $Compiler) { throw 'Pass -Compiler pointing to verified LLVM-MinGW Clang x64.' }
    $cc = (Get-Command $Compiler -ErrorAction Stop).Source
    $toolchain = Split-Path -Parent (Split-Path -Parent $cc)
    $ccVer = (& $cc --version | Out-String)
    if ($LASTEXITCODE -ne 0 -or $ccVer -notmatch 'x86_64-w64-windows-gnu') {
        throw "Windows x64 package requires LLVM-MinGW x86_64 Clang toolchain; got: $ccVer"
    }

    $outBase = if ([IO.Path]::IsPathRooted($OutDir)) { $OutDir } else { Join-Path $projectRoot $OutDir }
    $distRoot = Join-Path $outBase $Tag
    if (Test-Path -LiteralPath $distRoot) { Remove-Item -Recurse -Force -LiteralPath $distRoot }
    New-Item -ItemType Directory -Force -Path $distRoot | Out-Null

    $sourceZipName = 'Ternfold_Interpreter_Source_2026-12-11.zip'
    $winZipName = 'Ternfold_Interpreter_Windows_x64_2026-12-11.zip'
    $sourceZipPath = Join-Path $distRoot $sourceZipName
    $winZipPath = Join-Path $distRoot $winZipName

    $tracked = @(git -C $projectRoot -c core.quotepath=false ls-files)
    if ($LASTEXITCODE -ne 0 -or -not $tracked.Count) {
        throw 'Git file listing failed; commit files cleanly before packaging.'
    }
    $sourceFiles = @($tracked | Where-Object {
        $_ -notmatch '^(build|dist|demo-output|output|tmp|\.uv-cache|\.venv)/' -and
        $_ -notmatch '\.(exe|o|obj|out|pdb|tmp)$'
    } | Sort-Object)

    Add-Type -AssemblyName System.IO.Compression
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $srcArchive = [IO.Compression.ZipFile]::Open($sourceZipPath, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($rel in $sourceFiles) {
            $full = Join-Path $projectRoot $rel
            if (-not (Test-Path -LiteralPath $full -PathType Leaf)) { throw "Missing tracked file: $rel" }
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($srcArchive, $full, $rel, [IO.Compression.CompressionLevel]::Optimal) | Out-Null
        }
    } finally {
        $srcArchive.Dispose()
    }
    $sourceSha = (Get-FileHash -Algorithm SHA256 -LiteralPath $sourceZipPath).Hash.ToLowerInvariant()
    $utf8NoBom = [Text.UTF8Encoding]::new($false)
    [IO.File]::WriteAllText("$sourceZipPath.sha256", "$sourceSha  $sourceZipName`n", $utf8NoBom)

    $srcManifest = [ordered]@{
        format = 'ternfold-interpreter-archive-manifest'
        schema_version = 1
        package = $sourceZipName
        sha256 = $sourceSha
        file_count = $sourceFiles.Count
        files = @($sourceFiles | ForEach-Object {
            $p = Join-Path $projectRoot $_
            [ordered]@{
                path = $_
                bytes = (Get-Item -LiteralPath $p).Length
                sha256 = (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToLowerInvariant()
            }
        })
    } | ConvertTo-Json -Depth 4
    [IO.File]::WriteAllText((Join-Path $distRoot ($sourceZipName + '.manifest.json')), $srcManifest + "`n", $utf8NoBom)

    $stage = Join-Path $distRoot '_stage_win64'
    $binDir = Join-Path $stage 'bin/windows-x64'
    $licDir = Join-Path $stage 'licenses/windows-x64'
    $bundleSrcDir = Join-Path $stage 'source'
    $samplesDir = Join-Path $stage 'samples'
    New-Item -ItemType Directory -Force -Path $binDir, $licDir, $bundleSrcDir, $samplesDir | Out-Null

    $compilerSources = @(
        'src/source.c', 'src/lexer.c', 'src/report.c', 'src/source_manager.c',
        'src/diagnostics.c', 'src/token_dump.c', 'src/symbol_table.c', 'src/visual_trace.c',
        'src/semantic_report.c', 'src/ast.c', 'src/parser.c', 'src/ast_dump.c', 'src/resolve.c',
        'src/types.c', 'src/type_operators.c', 'src/typed_signatures.c',
        'src/literal_value.c', 'src/numeric.c', 'src/checked_numeric.c',
        'src/pattern_coverage.c', 'src/typed_patterns.c', 'src/check_constants.c',
        'src/check_builtins.c', 'src/check.c', 'src/check_pipeline.c',
        'src/machine_plan.c', 'src/plan_dump.c',
        'src/core/nodes.c', 'src/core/primitive_rules.c', 'src/core/lower_types.c',
        'src/core/lower_constants.c', 'src/core/lower_match.c', 'src/core/lower.c',
        'src/core/verify.c', 'src/core/optimize.c', 'src/core/dump.c',
        'src/execution/values.c', 'src/execution/scalars.c', 'src/execution/operations.c',
        'src/execution/builtins.c', 'src/execution/repl_value.c', 'src/execution/trace.c',
        'src/execution/trace_value.c', 'src/execution/trace_io.c', 'src/execution/trace_artifact.c',
        'src/execution/interpreter.c', 'src/execution/host_io.c', 'src/execution/driver_run.c',
        'src/backend/c_nodes.c', 'src/backend/c_metadata.c', 'src/backend/lifetimes.c',
        'src/backend/c_emit.c', 'src/backend/native_build.c', 'src/backend/driver_native.c',
        'src/repl_input.c', 'src/repl.c', 'src/formatting/format.c',
        'src/editor/snapshot.c', 'src/editor/protocol.c', 'src/compiler_main.c'
    )
    $exeOut = Join-Path $binDir 'ternfold.exe'
    $guiOut = Join-Path $binDir 'ternfold-gui.exe'
    $flags = @('-std=c17', '-O2', '-Wall', '-Wextra', '-Werror', '-pedantic', '-Wconversion', '-Wshadow',
               '-fno-fast-math', '-ffp-contract=off', '-static', '-Iinclude')
    & $cc @flags @compilerSources -o $exeOut
    if ($LASTEXITCODE -ne 0) { throw 'Static Windows CLI binary build failed.' }

    $guiFlags = @('-std=c17', '-O2', '-Wall', '-Wextra', '-Werror', '-pedantic', '-Wconversion', '-Wshadow', '-mwindows')
    & $cc @guiFlags 'src/gui_win32.c' -luser32 -lgdi32 -lcomdlg32 -lshell32 -o $guiOut
    if ($LASTEXITCODE -ne 0) { throw 'Windows Win32 GUI binary build failed.' }

    $inspector = Join-Path (Split-Path -Parent $cc) 'llvm-readobj.exe'
    $cliImports = (& $inspector --file-headers --coff-imports $exeOut | Out-String)
    if ($LASTEXITCODE -ne 0 -or $cliImports -notmatch 'IMAGE_FILE_MACHINE_AMD64') {
        throw 'Built CLI binary is not a valid Windows x64 PE executable.'
    }
    $guiImports = (& $inspector --file-headers --coff-imports $guiOut | Out-String)
    if ($LASTEXITCODE -ne 0 -or $guiImports -notmatch 'IMAGE_FILE_MACHINE_AMD64') {
        throw 'Built GUI binary is not a valid Windows x64 PE executable.'
    }
    foreach ($impText in @($cliImports, $guiImports)) {
        $dlls = @([regex]::Matches($impText, '(?m)^\s+Name: (\S+\.dll)\s*$') | ForEach-Object { $_.Groups[1].Value })
        foreach ($dll in $dlls) {
            if ($dll -notmatch '^(?i:KERNEL32\.dll|ADVAPI32\.dll|SHELL32\.dll|USER32\.dll|GDI32\.dll|comdlg32\.dll|api-ms-win-crt-[a-z0-9-]+\.dll|ucrtbase\.dll)$') {
                throw "Unexpected external DLL dependency: $dll"
            }
        }
    }

    $sanVer = $ccVer.Replace($toolchain.Replace('\', '/'), '<toolchain>').Replace($toolchain, '<toolchain>')
    $sanCliImp = $cliImports.Replace($exeOut, 'bin/windows-x64/ternfold.exe')
    $sanGuiImp = $guiImports.Replace($guiOut, 'bin/windows-x64/ternfold-gui.exe')
    [IO.File]::WriteAllText((Join-Path $binDir 'BUILD_INFO.txt'),
        "Compiler:`n$sanVer`nCLI Flags: $($flags -join ' ')`n$sanCliImp`nGUI Flags: $($guiFlags -join ' ')`n$sanGuiImp", $utf8NoBom)

    if (Test-Path -LiteralPath (Join-Path $toolchain 'LICENSE.TXT')) {
        Copy-Item -LiteralPath (Join-Path $toolchain 'LICENSE.TXT') -Destination (Join-Path $licDir 'LLVM-LICENSE.txt')
    }
    foreach ($licName in @('COPYING', 'COPYING.MinGW-w64.txt', 'COPYING.MinGW-w64-runtime.txt', 'COPYING.winpthreads.txt', 'COPYING.winstorecompat.txt')) {
        $licPath = Join-Path $toolchain "x86_64-w64-mingw32/share/mingw32/$licName"
        if (Test-Path -LiteralPath $licPath) { Copy-Item -LiteralPath $licPath -Destination $licDir }
    }

    foreach ($rel in $sourceFiles) {
        $dest = Join-Path $bundleSrcDir $rel
        $parent = Split-Path -Parent $dest
        if (-not (Test-Path -LiteralPath $parent)) { New-Item -ItemType Directory -Force -Path $parent | Out-Null }
        Copy-Item -LiteralPath (Join-Path $projectRoot $rel) -Destination $dest
    }
    Copy-Item -Path (Join-Path $projectRoot 'examples/interpreter/*') -Destination $samplesDir -Recurse -Force
    Copy-Item -LiteralPath (Join-Path $projectRoot 'FINAL_DOCUMENT.md') -Destination (Join-Path $stage 'FINAL_DOCUMENT.md')
    Copy-Item -LiteralPath $sourceZipPath -Destination (Join-Path $stage 'source-original.zip')

    $runWinSrc = [IO.File]::ReadAllText((Join-Path $projectRoot 'scripts/Run-Windows.cmd'))
    $runWinCrLf = $runWinSrc.Replace("`r`n", "`n").Replace("`n", "`r`n")
    [IO.File]::WriteAllText((Join-Path $stage 'Run-Windows.cmd'), $runWinCrLf, $utf8NoBom)

    $runGuiSrc = [IO.File]::ReadAllText((Join-Path $projectRoot 'scripts/Run-GUI.cmd'))
    $runGuiCrLf = $runGuiSrc.Replace("`r`n", "`n").Replace("`n", "`r`n")
    [IO.File]::WriteAllText((Join-Path $stage 'Run-GUI.cmd'), $runGuiCrLf, $utf8NoBom)

    $bundleReadme = @"
# Ternfold C17 Interpreter (Windows x64 USB-Portable Bundle)

Self-contained archive for `COSC 303: Programming Language Design` (BSCS 3-2, Group 1). Includes native `bin\windows-x64\ternfold.exe`, the Win32 desktop workbench `bin\windows-x64\ternfold-gui.exe`, ready-to-run `samples\`, consolidated documentation `FINAL_DOCUMENT.md`, and the verified source tree under `source\`.

## Quick start (USB or local extract, no compiler required)

- Desktop GUI workbench: double-click `Run-GUI.cmd`.
- Batch CLI demonstration and visual traces: double-click `Run-Windows.cmd` or run `Run-Windows.cmd --batch`.
- Custom `.tfd` program: `Run-Windows.cmd path\to\program.tfd [stdin.txt]`.
"@
    [IO.File]::WriteAllText((Join-Path $stage 'README.md'), $bundleReadme, $utf8NoBom)

    $stageMarker = '\_stage_win64\'
    $payloadFiles = @(Get-ChildItem -LiteralPath $stage -File -Recurse | Sort-Object FullName)
    $shaRows = @($payloadFiles | ForEach-Object {
        $idx = $_.FullName.LastIndexOf($stageMarker)
        if ($idx -lt 0) { throw "Unexpected stage path: $($_.FullName)" }
        $rel = $_.FullName.Substring($idx + $stageMarker.Length).Replace('\', '/')
        $h = (Get-FileHash -Algorithm SHA256 -LiteralPath $_.FullName).Hash.ToLowerInvariant()
        "$h  $rel"
    } | Sort-Object)
    [IO.File]::WriteAllText((Join-Path $stage 'SHA256SUMS'), ($shaRows -join "`n") + "`n", $utf8NoBom)

    $allStage = @(Get-ChildItem -LiteralPath $stage -File -Recurse | Sort-Object FullName)
    $winArchive = [IO.Compression.ZipFile]::Open($winZipPath, [IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($item in $allStage) {
            $idx = $item.FullName.LastIndexOf($stageMarker)
            if ($idx -lt 0) { throw "Unexpected stage path: $($item.FullName)" }
            $rel = $item.FullName.Substring($idx + $stageMarker.Length).Replace('\', '/')
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($winArchive, $item.FullName, $rel, [IO.Compression.CompressionLevel]::Optimal) | Out-Null
        }
    } finally {
        $winArchive.Dispose()
    }
    $winSha = (Get-FileHash -Algorithm SHA256 -LiteralPath $winZipPath).Hash.ToLowerInvariant()
    [IO.File]::WriteAllText("$winZipPath.sha256", "$winSha  $winZipName`n", $utf8NoBom)

    $winManifest = [ordered]@{
        format = 'ternfold-interpreter-archive-manifest'
        schema_version = 1
        package = $winZipName
        sha256 = $winSha
        source_package = $sourceZipName
        source_sha256 = $sourceSha
        file_count = $allStage.Count
        files = @($allStage | ForEach-Object {
            $idx = $_.FullName.LastIndexOf($stageMarker)
            $rel = $_.FullName.Substring($idx + $stageMarker.Length).Replace('\', '/')
            [ordered]@{
                path = $rel
                bytes = $_.Length
                sha256 = (Get-FileHash -Algorithm SHA256 -LiteralPath $_.FullName).Hash.ToLowerInvariant()
            }
        })
    } | ConvertTo-Json -Depth 4
    [IO.File]::WriteAllText((Join-Path $distRoot ($winZipName + '.manifest.json')), $winManifest + "`n", $utf8NoBom)

    Remove-Item -Recurse -Force -LiteralPath $stage

    Write-Output "PASS: packaged $sourceZipName ($sourceSha)"
    Write-Output "PASS: packaged $winZipName ($winSha)"
    Write-Output "Artifacts in: $distRoot"
} finally { Pop-Location }
