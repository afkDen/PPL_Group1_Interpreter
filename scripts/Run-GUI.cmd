@echo off
setlocal
set "GUI_EXE=%~dp0bin\windows-x64\ternfold-gui.exe"
if not exist "%GUI_EXE%" set "GUI_EXE=%~dp0..\build\ternfold-gui.exe"
if not exist "%GUI_EXE%" (
  echo Unable to locate ternfold-gui.exe next to Run-GUI.cmd. 1>&2
  exit /b 1
)
if /i "%~1"=="--self-test" (
  start "" /wait "%GUI_EXE%" --self-test
  exit /b %errorlevel%
)
start "" "%GUI_EXE%" %*
exit /b 0
