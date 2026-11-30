@echo off
setlocal
cd /d "%~dp0"
set "QT_PLUGIN_PATH=%~dp0"
set "QT_QPA_PLATFORM_PLUGIN_PATH=%~dp0platforms"
set "QT_QPA_PLATFORM=windows"
set "QT_QPA_GENERIC_PLUGINS="
set "QT_QPA_PLATFORMTHEME="
set "QT_DEBUG_PLUGINS=1"
set "QT_FORCE_STDERR_LOGGING=1"
set "LOG=%TEMP%\PDFBoard-startup-diagnostic.txt"
ver > "%LOG%"
echo Package directory: %~dp0 >> "%LOG%"
dir platforms\qwindows.dll >> "%LOG%" 2>&1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0VerifyPortable.ps1" >> "%LOG%" 2>&1
if errorlevel 1 goto showlog
"%~dp0PDFBoardCheck.exe" >> "%LOG%" 2>&1
echo Probe exit code: %errorlevel% >> "%LOG%"
:showlog
start "" notepad.exe "%LOG%"
endlocal
