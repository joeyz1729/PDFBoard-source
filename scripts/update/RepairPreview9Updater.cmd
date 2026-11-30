@echo off
setlocal
cd /d "%~dp0"
if not exist "PDFBoard.exe" exit /b 2
if not exist ".pdfboard-update\runner" mkdir ".pdfboard-update\runner"
for %%F in (Qt6Core.dll icuin74.dll icuuc74.dll icudt74.dll zlib1.dll double-conversion.dll pcre2-16.dll zstd.dll concrt140.dll msvcp140.dll msvcp140_1.dll msvcp140_2.dll vcruntime140.dll vcruntime140_1.dll) do if exist "%%F" copy /Y "%%F" ".pdfboard-update\runner\%%F" >nul
echo Updater dependencies prepared. Open PDFBoard and check for updates.
pause
endlocal
