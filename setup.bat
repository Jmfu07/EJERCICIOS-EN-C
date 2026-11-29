@echo off
rem ============================================
rem  Setup C/C++ para Windows - doble clic aqui
rem  Lanza setup.ps1 sin restricciones de politica
rem ============================================
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1"
echo.
pause
