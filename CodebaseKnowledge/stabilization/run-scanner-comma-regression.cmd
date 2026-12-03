@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cd /d "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\stabilization"
node "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\tools\Generate-ScannerCommaTests.js"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W3 /Fe:scanner-comma-regression.exe scanner-comma-regression.cpp user32.lib
if errorlevel 1 exit /b 1
scanner-comma-regression.exe > scanner-comma-regression-results.txt
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W3 /DTEST_MULTILANG /Fe:scanner-comma-multi-regression.exe scanner-comma-regression.cpp user32.lib
if errorlevel 1 exit /b 1
scanner-comma-multi-regression.exe > scanner-comma-multi-regression-results.txt
if errorlevel 1 exit /b 1
type scanner-comma-regression-results.txt
type scanner-comma-multi-regression-results.txt
