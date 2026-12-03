@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cd /d "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\stabilization"
node "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\tools\Generate-ScriptBoundaryTests.js"
if errorlevel 1 exit /b 1
cl /nologo /EHsc /W3 /Fe:script-boundary-regression.exe script-boundary-regression.cpp
if errorlevel 1 exit /b 1
script-boundary-regression.exe > script-boundary-regression-results.txt
if errorlevel 1 exit /b 1
type script-boundary-regression-results.txt
