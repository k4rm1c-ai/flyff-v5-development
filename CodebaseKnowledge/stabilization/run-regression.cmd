@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cd /d "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\stabilization"
cl /nologo /EHsc /W3 /DBASELINE /Fe:regression-baseline.exe regression-baseline.cpp
if errorlevel 1 exit /b 1
regression-baseline.exe > regression-baseline-results.txt
if errorlevel 1 exit /b 1
type regression-baseline-results.txt
cl /nologo /EHsc /W3 /Fe:regression-working.exe regression-working.cpp
if errorlevel 1 exit /b 1
regression-working.exe > regression-working-results.txt
if errorlevel 1 exit /b 1
type regression-working-results.txt
