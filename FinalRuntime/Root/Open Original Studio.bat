@echo off
setlocal
cd /d "%~dp0"
set "FLYFF_ORIGINAL_STUDIO_PORT=8767"
set "STUDIO_PY=%LOCALAPPDATA%\Python\pythoncore-3.15-64\python.exe"
if not exist "%STUDIO_PY%" set "STUDIO_PY=python.exe"
"%STUDIO_PY%" -B -c "import urllib.request; urllib.request.urlopen('http://127.0.0.1:8767/v2/stats',timeout=2).read()" >nul 2>&1
if not errorlevel 1 (
  start "" "http://127.0.0.1:8767/"
  exit /b 0
)
start "Original Studio" /min "%STUDIO_PY%" -B -u "%~dp0ResourceStudio\OriginalStudio\app.py"
"%STUDIO_PY%" -B -c "import urllib.request,time,sys; url='http://127.0.0.1:8767/v2/stats'; exec('for _ in range(40):\n try:\n  urllib.request.urlopen(url,timeout=2).read();sys.exit(0)\n except Exception:time.sleep(0.5)');sys.exit(1)"
if errorlevel 1 (
  echo Original Studio did not respond. Check the Studio window.
  pause
  exit /b 1
)
start "" "http://127.0.0.1:8767/"
