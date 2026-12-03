@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
node "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\tools\Prepare-IsolatedBuild020.js"
if errorlevel 1 exit /b 1
node "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\tools\Run-IsolatedBuild020.js"
