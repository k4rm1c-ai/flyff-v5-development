@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cd /d "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\stabilization"
node "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\tools\Generate-SaveDeleteTests.js"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W3 /Fe:save-delete-regression.exe save-delete-regression.cpp
if errorlevel 1 exit /b 1
save-delete-regression.exe > save-delete-regression-results.txt
if errorlevel 1 exit /b 1
type save-delete-regression-results.txt
