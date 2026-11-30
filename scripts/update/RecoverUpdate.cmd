@echo off
if not exist "%~dp0.pdfboard-update\runner\PDFBoardUpdater.exe" exit /b 2
start "" "%~dp0.pdfboard-update\runner\PDFBoardUpdater.exe" --root "%~dp0." --recover
