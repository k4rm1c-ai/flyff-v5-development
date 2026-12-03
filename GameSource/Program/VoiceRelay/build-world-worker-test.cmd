@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /W4 /MD /Fo:"%~dp0..\..\..\Run\VoiceWorldWorkerTest.obj" /Fe:"%~dp0..\..\..\Run\VoiceWorldWorkerTest.exe" "%~dp0test_world_worker.cpp" bcrypt.lib crypt32.lib
if errorlevel 1 exit /b %errorlevel%
"%~dp0..\..\..\Run\VoiceWorldWorkerTest.exe"
exit /b %errorlevel%
