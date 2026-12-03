@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cd /d "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\stabilization"
cl /nologo /EHsc /W3 /DBASELINE /Fe:archive-baseline.exe archive-baseline.cpp
if errorlevel 1 exit /b 1
archive-baseline.exe > archive-baseline-results.txt
if errorlevel 1 exit /b 1
type archive-baseline-results.txt
cl /nologo /EHsc /W3 /Fe:archive-working.exe archive-working.cpp
if errorlevel 1 exit /b 1
archive-working.exe > archive-working-results.txt
if errorlevel 1 exit /b 1
type archive-working-results.txt
