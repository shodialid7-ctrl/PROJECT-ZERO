@echo off
setlocal
cd /d "%~dp0"
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.5"
if not exist "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" (
 echo Set UE_ROOT to the installed Unreal Engine 5.5 directory.
 pause
 exit /b 1
)
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" ProjectZeroEditor Win64 Development -Project="%CD%\ProjectZero.uproject" -WaitMutex
if errorlevel 1 goto fail
call "%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%CD%\ProjectZero.uproject" -noP4 -platform=Win64 -clientconfig=Development -build -cook -map=/Engine/Maps/Entry -stage -pak -archive -archivedirectory="%CD%\WindowsBuild" -utf8output
if errorlevel 1 goto fail
echo Done. See WindowsBuild.
pause
exit /b 0
:fail
echo Build failed. See the first error above.
pause
exit /b 1
