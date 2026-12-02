@echo off
setlocal
set "PROJ=%~dp0LH.uproject"
set "LOG=%~dp0Saved\BuildPlugin.log"
tasklist /FI "IMAGENAME eq UnrealEditor.exe" | find /I "UnrealEditor.exe" >nul
if not errorlevel 1 (
  echo Unreal Editor dang chay. Hay dong Unreal Editor roi chay lai file nay.
  pause
  exit /b 1
)
set "UE=T:\UE_5.8"
if not exist "%UE%\Engine\Build\BatchFiles\Build.bat" set "UE=D:\UE_5.8"
echo Dang build plugin TanVienPreview bang %UE% ...
echo Ket qua ghi vao: %LOG%
call "%UE%\Engine\Build\BatchFiles\Build.bat" -Project="%PROJ%" -TargetType=Editor Development Win64 -WaitMutex -NoHotReloadFromIDE > "%LOG%" 2>&1
set "RC=%ERRORLEVEL%"
echo EXITCODE=%RC%>> "%LOG%"
if "%RC%"=="0" (echo BUILD THANH CONG) else (echo BUILD LOI, ma loi %RC%. Nhan Claude de doc log.)
pause
