@echo off
rem Opens Ghidra with the project that tools/ghidra_setup.py makes (ghidra/RebelStrike.gpr).
set "JAVA_HOME=%~dp0vendor\jdk25\jdk-25.0.5.1+2"
set "GHIDRA=%~dp0vendor\ghidra\ghidra_12.2_PUBLIC\ghidraRun.bat"
if not exist "%GHIDRA%" echo %GHIDRA% is missing: README.md, Setup, says where to get Ghidra.& pause & exit /b 1
if not exist "%JAVA_HOME%\bin\java.exe" echo %JAVA_HOME% is missing: README.md, Setup, says where to get Java.& pause & exit /b 1
set "PATH=%JAVA_HOME%\bin;%PATH%"
if not defined GHIDRA_GUI_MAXMEM set "GHIDRA_GUI_MAXMEM=8G"
call "%GHIDRA%"
