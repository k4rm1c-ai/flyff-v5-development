@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b 1
cd /d "C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\CodebaseKnowledge\stabilization"
cl /nologo /EHsc /W3 /Fe:database-restore-regression.exe database-restore-regression.cpp
if errorlevel 1 exit /b 1
database-restore-regression.exe > database-restore-regression-results.txt
if errorlevel 1 exit /b 1
type database-restore-regression-results.txt
