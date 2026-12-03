@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cd /d "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\stabilization"
node "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\tools\Generate-ScannerTokenTests.js"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W3 /Fe:scanner-token-regression.exe scanner-token-regression.cpp user32.lib
if errorlevel 1 exit /b 1
scanner-token-regression.exe > scanner-token-regression-results.txt
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W3 /DTEST_MULTILANG /Fe:scanner-token-multi-regression.exe scanner-token-regression.cpp user32.lib
if errorlevel 1 exit /b 1
scanner-token-multi-regression.exe > scanner-token-multi-regression-results.txt
if errorlevel 1 exit /b 1
type scanner-token-regression-results.txt
type scanner-token-multi-regression-results.txt