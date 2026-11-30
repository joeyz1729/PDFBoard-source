@echo off
setlocal
set "PROJECT=%~dp0.."
set "ROOT=%~dp0..\.."
set "QT=%ROOT%\.tools\Qt\6.9.1\msvc2022_64"
set "VCVARS=%ROOT%\.tools\VSBuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" exit /b 2
if not exist "%QT%\bin\qmake.exe" exit /b 3
call "%VCVARS%" >nul
if errorlevel 1 exit /b %errorlevel%
set "PATH=%QT%\bin;%PATH%"
cd /d "%ROOT%\OpenBoard-ThirdParty\quazip"
qmake quazip.pro "QT+=core5compat" "CONFIG+=release" "CONFIG-=debug"
if errorlevel 1 exit /b %errorlevel%
nmake /NOLOGO release
if errorlevel 1 exit /b %errorlevel%
cd /d "%PROJECT%"
qmake OpenBoard.pro "CONFIG+=release" "CONFIG-=debug"
if errorlevel 1 exit /b %errorlevel%
nmake /NOLOGO release
if errorlevel 1 exit /b %errorlevel%
cd /d "%PROJECT%\updater"
qmake Updater.pro
if errorlevel 1 exit /b %errorlevel%
nmake /NOLOGO
if errorlevel 1 exit /b %errorlevel%
cd /d "%PROJECT%\tools\plugin-probe"
qmake PluginProbe.pro
if errorlevel 1 exit /b %errorlevel%
nmake /NOLOGO
exit /b %errorlevel%
