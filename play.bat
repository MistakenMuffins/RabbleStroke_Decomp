@echo off
rem Opens the Rebel Strike launcher.
where pythonw >nul 2>nul || (echo Python 3 was not found. Install it, then try again. & pause & exit /b 1)
start "" pythonw "%~dp0launcher\launcher.pyw"
