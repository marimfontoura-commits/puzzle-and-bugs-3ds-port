@echo off
chcp 65001 >nul
net session >nul 2>&1
if errorlevel 1 (
  echo O Windows vai pedir permissao para o 3DS alcancar este computador. Responda Sim.
  set "SELF=%~f0"
  powershell -NoProfile -Command "try { Start-Process -FilePath $env:SELF -Verb RunAs } catch { exit 1 }"
  if errorlevel 1 (
    echo Sem a permissao, o firewall barra o 3DS. Abra de novo e responda Sim.
    pause
  )
  exit /b
)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0enviar.ps1"
pause
