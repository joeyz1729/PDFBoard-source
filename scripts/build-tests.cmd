@echo off
setlocal
set "ROOT=%~dp0..\.."
call "%ROOT%\.tools\VSBuildTools\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
set "PATH=%ROOT%\.tools\Qt\6.9.1\msvc2022_64\bin;%PATH%"
cd /d "%~dp0.."
qmake PDFBoardTests.pro -o Makefile.Tests "CONFIG+=release" "CONFIG-=debug"
if errorlevel 1 exit /b 1
nmake /f Makefile.Tests release
