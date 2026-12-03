@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cd /d "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\stabilization"
node "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\tools\Generate-SavePreflightTests.js"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W3 /Fe:save-preflight-regression.exe save-preflight-regression.cpp
if errorlevel 1 exit /b 1
save-preflight-regression.exe > save-preflight-regression-results.txt
if errorlevel 1 exit /b 1
type save-preflight-regression-results.txt
