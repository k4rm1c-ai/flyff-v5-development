@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cd /d "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\stabilization"
node "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\tools\Generate-PrescanWorldTests.js"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W3 /Fe:prescan-world-regression.exe prescan-world-regression.cpp
if errorlevel 1 exit /b 1
prescan-world-regression.exe > prescan-world-regression-results.txt
if errorlevel 1 exit /b 1
type prescan-world-regression-results.txt
