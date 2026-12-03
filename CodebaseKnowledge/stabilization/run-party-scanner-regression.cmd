@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cd /d "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\stabilization"
cl /nologo /EHsc /W3 /DBASELINE /Fe:party-scanner-baseline.exe party-scanner-baseline.cpp
if errorlevel 1 exit /b 1
party-scanner-baseline.exe > party-scanner-baseline-results.txt
if errorlevel 1 exit /b 1
type party-scanner-baseline-results.txt
cl /nologo /EHsc /W3 /Fe:party-scanner-working.exe party-scanner-working.cpp
if errorlevel 1 exit /b 1
party-scanner-working.exe > party-scanner-working-results.txt
if errorlevel 1 exit /b 1
type party-scanner-working-results.txt
