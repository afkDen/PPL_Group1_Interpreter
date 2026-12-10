@echo off
setlocal DisableDelayedExpansion
set "CUSTOM_INPUT="
set "CUSTOM_STDIN="
if not "%~1"=="" if /i not "%~1"=="--batch" if /i not "%~1"=="--demo" (
  set "CUSTOM_INPUT=%~f1"
  if not "%~2"=="" if /i not "%~2"=="--batch" set "CUSTOM_STDIN=%~f2"
)

cd /d "%~dp0"
if not exist demo-output mkdir demo-output

if not defined CUSTOM_INPUT goto :demo

if exist demo-output\exec.tfdtrace del /f /q demo-output\exec.tfdtrace
if exist demo-output\exec.tfdtrace.origins del /f /q demo-output\exec.tfdtrace.origins
echo === Running Custom Program: "%CUSTOM_INPUT%" ===
if defined CUSTOM_STDIN (
  "%~dp0bin\windows-x64\ternfold.exe" run "%CUSTOM_INPUT%" --stdin-file "%CUSTOM_STDIN%" --trace demo-output\exec.tfdtrace > demo-output\run-output.txt 2> demo-output\run-diagnostics.txt
) else (
  "%~dp0bin\windows-x64\ternfold.exe" run "%CUSTOM_INPUT%" --trace demo-output\exec.tfdtrace > demo-output\run-output.txt 2> demo-output\run-diagnostics.txt
)
set "rc=%errorlevel%"
"%~dp0bin\windows-x64\ternfold.exe" tokens "%CUSTOM_INPUT%" --trace-dfa > demo-output\tokens.txt 2> demo-output\dfa-trace.txt
"%~dp0bin\windows-x64\ternfold.exe" ast "%CUSTOM_INPUT%" --tree > demo-output\ast-tree.txt 2> demo-output\ast-diagnostics.txt
"%~dp0bin\windows-x64\ternfold.exe" semantic "%CUSTOM_INPUT%" --trace-semantic > demo-output\semantic-trace.txt 2> demo-output\semantic-diagnostics.txt
"%~dp0bin\windows-x64\ternfold.exe" core "%CUSTOM_INPUT%" > demo-output\core-ir.txt 2> demo-output\core-diagnostics.txt
if exist demo-output\exec.tfdtrace "%~dp0bin\windows-x64\ternfold.exe" replay demo-output\exec.tfdtrace > demo-output\exec-replay.txt 2> demo-output\replay-diagnostics.txt
echo Done. Outputs written to "%~dp0demo-output\"
exit /b %rc%

:demo
set "SAMP_DIR=%~dp0samples"
if not exist "%SAMP_DIR%\complete.tfd" set "SAMP_DIR=%~dp0source\examples\interpreter"
if exist demo-output\exec.tfdtrace del /f /q demo-output\exec.tfdtrace
if exist demo-output\exec.tfdtrace.origins del /f /q demo-output\exec.tfdtrace.origins

echo === Step 1: Complete Showcase (Modules, I/O, Machine, Trace ^& Replay) ===
"%~dp0bin\windows-x64\ternfold.exe" run "%SAMP_DIR%\complete.tfd" --stdin-file "%SAMP_DIR%\complete.stdin.txt" --trace demo-output\exec.tfdtrace > demo-output\run-output.txt 2> demo-output\run-diagnostics.txt
set "rc=%errorlevel%"
if errorlevel 1 exit /b %rc%
"%~dp0bin\windows-x64\ternfold.exe" replay demo-output\exec.tfdtrace > demo-output\exec-replay.txt 2> demo-output\replay-diagnostics.txt

echo === Step 2: Visual Stage Traversals (DFA, AST Tree, Semantic DAG, Core IR) ===
"%~dp0bin\windows-x64\ternfold.exe" tokens "%SAMP_DIR%\complete.tfd" --trace-dfa > demo-output\tokens.txt 2> demo-output\dfa-trace.txt
"%~dp0bin\windows-x64\ternfold.exe" ast "%SAMP_DIR%\complete.tfd" --tree > demo-output\ast-tree.txt 2> demo-output\ast-diagnostics.txt
"%~dp0bin\windows-x64\ternfold.exe" semantic "%SAMP_DIR%\complete.tfd" --semantic-table demo-output --trace-semantic > demo-output\semantic-trace.txt 2> demo-output\semantic-diagnostics.txt
"%~dp0bin\windows-x64\ternfold.exe" core "%SAMP_DIR%\complete.tfd" > demo-output\core-ir.txt 2> demo-output\core-diagnostics.txt

echo === Step 3: Multi-File Modules ^& Clean Fault Rollback (R002) ===
"%~dp0bin\windows-x64\ternfold.exe" run "%SAMP_DIR%\modules\main.tfd" > demo-output\modules-output.txt 2> demo-output\modules-diagnostics.txt
"%~dp0bin\windows-x64\ternfold.exe" run "%SAMP_DIR%\runtime-faults.tfd" > demo-output\fault-stdout.txt 2> demo-output\fault-diagnostics.txt

echo Done. Outputs written to "%~dp0demo-output\"
if /i not "%~1"=="--batch" if /i not "%~2"=="--batch" pause
exit /b %rc%
