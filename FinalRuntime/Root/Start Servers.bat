@echo off
title FlyFF V5 - start servers
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\start-original.ps1" -NoClient
pause

