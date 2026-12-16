@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "PROJECT=%~dp0PROJECT_ZERO.uproject"
set "LOGDIR=%~dp0Saved\Logs"
set "BUILDLOG=%LOGDIR%\Start-ProjectZero-build.log"
set "OPTIONS=-game -windowed -ResX=1280 -ResY=720"
if /i "%~1"=="-editor" (
    set "OPTIONS="
    shift /1
)
if not "%~2"=="" goto :usage
if not exist "%PROJECT%" (
    echo Missing "%PROJECT%". Extract the entire project first.
    goto :setupError
)

rem An explicit path wins. Do not silently select a different UE release.
set "ROOT=%~1"
if not defined ROOT set "ROOT=%UE_ROOT%"
if defined ROOT goto :checkRoot
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.9" /v InstalledDirectory /reg:64 2^>nul') do if /i "%%A"=="REG_SZ" set "ROOT=%%B"
if defined ROOT if exist "%ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" goto :checkRoot
set "ROOT=%ProgramFiles%\Epic Games\UE_5.9"

:checkRoot
if not "%ROOT:~1,2%"==":\" goto :usage
set "BUILD=%ROOT%\Engine\Build\BatchFiles\Build.bat"
set "EDITOR=%ROOT%\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%BUILD%" goto :noEngine
if not exist "%EDITOR%" goto :noEngine
if not exist "%LOGDIR%\" mkdir "%LOGDIR%"
if not exist "%LOGDIR%\" goto :noLog

echo Engine: "%ROOT%"
echo Project: "%PROJECT%"
echo Compiling PROJECT_ZEROEditor. First build may take several minutes.
echo Log: "%BUILDLOG%"
type nul > "%BUILDLOG%" || goto :noLog
>> "%BUILDLOG%" echo UE root: "%ROOT%"
if exist "%ROOT%\Engine\Build\Build.version" type "%ROOT%\Engine\Build\Build.version" >> "%BUILDLOG%"
call "%BUILD%" PROJECT_ZEROEditor Win64 Development -Project="%PROJECT%" -WaitMutex >> "%BUILDLOG%" 2>&1
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" (
    echo Build failed with code %RC%. Check the first error in "%BUILDLOG%".
    echo Check Visual Studio C++ tools and the Windows SDK. Close any running editor.
    goto :failed
)

echo Launching PROJECT ZERO...
"%EDITOR%" "%PROJECT%" %OPTIONS%
set "RC=%ERRORLEVEL%"
if "%RC%"=="0" exit /b 0
echo Unreal exited with code %RC%. See "%LOGDIR%".
goto :failed

:noEngine
echo UnrealEditor.exe or Build.bat not found under "%ROOT%".
echo Select your UE 5.9 folder, one level above Engine.
:usage
echo Usage: Start-ProjectZero.cmd [-editor] ["D:\Epic Games\UE_5.9"]
echo You can also set UE_ROOT to the full engine path.
goto :setupError

:noLog
echo Cannot write "%BUILDLOG%". Use a writable project directory.
:setupError
set "RC=2"
:failed
pause
exit /b %RC%
