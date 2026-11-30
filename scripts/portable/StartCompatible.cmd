@echo off
setlocal
cd /d "%~dp0"
set "QT_PLUGIN_PATH=%~dp0"
set "QT_QPA_PLATFORM_PLUGIN_PATH=%~dp0platforms"
set "QT_QPA_PLATFORM=windows"
set "QT_QPA_GENERIC_PLUGINS="
set "QT_QPA_PLATFORMTHEME="
start "" "%~dp0PDFBoard.exe" %*
endlocal
