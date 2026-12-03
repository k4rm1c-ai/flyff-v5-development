@echo off
title FlyFF V5 - stop
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\stop-original.ps1"
if errorlevel 1 echo Server shutdown did not complete. Read the message above; no forced kill was attempted.
pause

