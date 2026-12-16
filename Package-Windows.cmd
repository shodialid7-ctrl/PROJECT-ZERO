@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not exist "%~dp0Start-ProjectZero.cmd" (
    echo Missing Start-ProjectZero.cmd. Extract the entire project first.
    pause
    exit /b 2
)
rem Transfer control to the shared engine discovery and build script.
"%~dp0Start-ProjectZero.cmd" -package %*
