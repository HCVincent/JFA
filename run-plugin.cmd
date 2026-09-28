@echo off
setlocal
cd /d "%~dp0"
if defined JFA_NODE goto run
for %%I in (node.exe) do set "JFA_NODE=%%~$PATH:I"
if defined JFA_NODE goto run
set "JFA_NODE=%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\node\bin\node.exe"
:run
if not exist "%JFA_NODE%" (
 echo Node missing. Set JFA_NODE to node.exe.
 exit /b 1
)
"%JFA_NODE%" scripts\ue.mjs build
if errorlevel 1 exit /b 1
"%JFA_NODE%" scripts\ue.mjs launch /LivingVines/Examples/LV_Example -game -windowed -ResX=1920 -ResY=1080
exit /b %errorlevel%
