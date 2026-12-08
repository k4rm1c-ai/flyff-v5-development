@echo off
setlocal
cd /d "%~dp0"
set "STUDIO_PY=%LOCALAPPDATA%\Python\pythoncore-3.15-64\python.exe"
if not exist "%STUDIO_PY%" set "STUDIO_PY=python.exe"
"%STUDIO_PY%" -B "%~dp0ResourceStudio\OriginalStudio\desktop_launcher.py" %*
exit /b %ERRORLEVEL%
