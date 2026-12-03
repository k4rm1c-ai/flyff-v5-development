@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cd /d "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\stabilization"
node "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\tools\Generate-ResourceIOTests.js"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W3 /Fe:resource-io-regression.exe resource-io-regression.cpp
if errorlevel 1 exit /b 1
resource-io-regression.exe > resource-io-regression-results.txt
if errorlevel 1 exit /b 1
type resource-io-regression-results.txt
