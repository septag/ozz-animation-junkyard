@echo off
REM ---------------------------------------------------------------------------
REM export-to-junkyard.bat: exports ozz-animation runtime (fused sources +
REM headers) to Junkyard code/External/ozz. Run it after sync-junkyard.bat /
REM /junkyard-sync, once the port builds and checks cleanly.
REM
REM Usage: export-to-junkyard.bat [--dry-run] [--force] [--junkyard path\to\Junkyard]
REM   Junkyard path defaults to ..\Junkyard
REM ---------------------------------------------------------------------------
setlocal
pushd "%~dp0"

where python >nul 2>nul
if errorlevel 1 (
    echo python not found.
    popd
    exit /b 1
)

python build-utils\junkyard\export_junkyard.py %*
set RESULT=%ERRORLEVEL%

popd
endlocal & exit /b %RESULT%
