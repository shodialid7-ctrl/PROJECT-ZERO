@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "PROJECT=%~dp0PROJECT_ZERO.uproject"
set "LOGDIR=%~dp0Saved\Logs"
set "BUILDLOG=%LOGDIR%\Start-ProjectZero-build.log"
set "OPTIONS=-game -windowed -ResX=1280 -ResY=720"
set "PZ_PACKAGE=0"
if /i "%~1"=="-editor" (
    set "OPTIONS="
    shift /1
) else if /i "%~1"=="-package" (
    set "PZ_PACKAGE=1"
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
if "%PZ_PACKAGE%"=="1" goto :prepareArchive
if not exist "%LOGDIR%\" mkdir "%LOGDIR%"
if not exist "%LOGDIR%\" goto :noLog
goto :compile

:prepareArchive
set "PZ_UAT=%ROOT%\Engine\Build\BatchFiles\RunUAT.bat"
if not exist "%PZ_UAT%" (
    echo Missing "%PZ_UAT%". Check the Unreal Engine installation.
    goto :setupError
)
rem Reserve a fresh directory before writing anything. Never reuse a previous build.
set "PZ_OUT=%~dp0Artifacts\Development-%RANDOM%-%RANDOM%"
mkdir "%PZ_OUT%" || (
    echo Cannot create a new archive at "%PZ_OUT%". Check write access and try again.
    goto :setupError
)
set "BUILDLOG=%PZ_OUT%\Package.log"

:compile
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
if "%PZ_PACKAGE%"=="1" goto :package

echo Launching PROJECT ZERO...
"%EDITOR%" "%PROJECT%" %OPTIONS%
set "RC=%ERRORLEVEL%"
if "%RC%"=="0" exit /b 0
echo Unreal exited with code %RC%. See "%LOGDIR%".
goto :failed

:package
echo Packaging PROJECT ZERO for Win64 Development. See "%BUILDLOG%" for progress.
call "%PZ_UAT%" BuildCookRun -project="%PROJECT%" -noP4 -platform=Win64 -clientconfig=Development -build -cook -map=/Engine/Maps/Entry -stage -pak -package -prereqs -archive -archivedirectory="%PZ_OUT%\Game" -unattended -utf8output >> "%BUILDLOG%" 2>&1
set "RC=%ERRORLEVEL%"
if not "%RC%"=="0" (
    echo Packaging failed with code %RC%. Check disk space and the first error in "%BUILDLOG%".
    goto :failed
)
rem Skip the inner binary in Binaries\Win64. Users need the launcher beside the game data.
set "PZ_EXE="
for /r "%PZ_OUT%\Game" %%F in (PROJECT_ZERO*.exe) do (
    if /i "%%~nxF"=="PROJECT_ZERO.exe" if %%~zF GTR 0 if exist "%%~dpFPROJECT_ZERO\Content\Paks\" set "PZ_EXE=%%~fF"
)
if not defined PZ_EXE (
    echo UAT finished but the launcher or packaged content is missing. Check "%BUILDLOG%".
    >> "%BUILDLOG%" echo Missing nonempty PROJECT_ZERO.exe beside PROJECT_ZERO\Content\Paks.
    set "RC=3"
    goto :failed
)
>> "%BUILDLOG%" echo Packaged launcher: "%PZ_EXE%"
echo Packaged launcher: "%PZ_EXE%"
echo Keep the entire game folder together. Launch and test the game separately.
pause
exit /b 0

:noEngine
echo UnrealEditor.exe or Build.bat not found under "%ROOT%".
echo Select your UE 5.9 folder, one level above Engine.
:usage
echo Usage: Start-ProjectZero.cmd [-editor] ["D:\Epic Games\UE_5.9"]
echo        Package-Windows.cmd ["D:\Epic Games\UE_5.9"]
echo You can also set UE_ROOT to the full engine path.
goto :setupError

:noLog
echo Cannot write "%BUILDLOG%". Use a writable project directory.
:setupError
set "RC=2"
:failed
pause
exit /b %RC%
