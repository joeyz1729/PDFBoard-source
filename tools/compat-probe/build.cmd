@echo off
setlocal
if "%~2"=="" (
  echo Usage: build.cmd "vcvars64.bat" "empty output directory"
  exit /b 2
)
if not exist "%~1" exit /b 2
if exist "%~2\CompatLoaderProbe.exe" exit /b 3
if not exist "%~2" mkdir "%~2"
call "%~1" >nul
if errorlevel 1 exit /b %errorlevel%
pushd "%~2"
cl /nologo /EHsc /W4 /WX /MT /std:c++17 /D_WIN32_WINNT=0x0A00 "%~dp0main.cpp" /Fe:CompatLoaderProbe.exe /link /SUBSYSTEM:CONSOLE,6.02
set "RESULT=%errorlevel%"
popd
exit /b %RESULT%
