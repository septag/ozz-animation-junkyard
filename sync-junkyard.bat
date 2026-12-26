@echo off
REM ---------------------------------------------------------------------------
REM sync-junkyard.bat: syncs Junkyard Core into extern/junkyard/Core, re-applies
REM the mechanical STL-free transforms, then runs Claude Code with the
REM /junkyard-sync prompt to adapt ozz sources to any new change (upstream ozz
REM merge or Junkyard Core update).
REM
REM Usage: sync-junkyard.bat [--no-claude] [--headless] [path\to\Junkyard]
REM   --no-claude  Only copies Core files and runs junkyardify.py.
REM   --headless   Runs Claude non interactively (claude -p).
REM   Junkyard path defaults to ..\Junkyard
REM ---------------------------------------------------------------------------
setlocal EnableDelayedExpansion
pushd "%~dp0"

set JUNKYARD_DIR=..\Junkyard
set RUN_CLAUDE=1
set HEADLESS=0

:parse_args
if "%~1"=="" goto args_done
if /I "%~1"=="--no-claude" (
    set RUN_CLAUDE=0
) else if /I "%~1"=="--headless" (
    set HEADLESS=1
) else (
    set JUNKYARD_DIR=%~1
)
shift
goto parse_args
:args_done

if not exist "%JUNKYARD_DIR%\code\Core\Base.h" (
    echo Junkyard Core not found in "%JUNKYARD_DIR%\code\Core".
    goto fail
)

REM Remembers which Junkyard revision was synced previously, so the prompt can
REM diff Core changes.
set PREV_REV=unknown
if exist "extern\junkyard\REVISION.txt" set /p PREV_REV=<"extern\junkyard\REVISION.txt"
set NEW_REV=unknown
for /f %%i in ('git -C "%JUNKYARD_DIR%" rev-parse HEAD 2^>nul') do set NEW_REV=%%i

echo Syncing Junkyard Core "%JUNKYARD_DIR%\code\Core" (%PREV_REV% -^> %NEW_REV%)
REM /MIR mirrors the directory: files removed from Junkyard Core are removed here
REM too. Never edit extern\junkyard\Core directly.
robocopy "%JUNKYARD_DIR%\code\Core" "extern\junkyard\Core" /MIR /NFL /NDL /NJH /NJS /NP
if %ERRORLEVEL% GEQ 8 (
    echo robocopy failed with error %ERRORLEVEL%.
    goto fail
)
> "extern\junkyard\REVISION.txt" echo %NEW_REV%
> "extern\junkyard\PREVIOUS_REVISION.txt" echo %PREV_REV%

where python >nul 2>nul
if errorlevel 1 (
    echo python not found, can't run build-utils\junkyard\junkyardify.py.
    goto fail
)

echo Applying mechanical STL-free transforms...
python build-utils\junkyard\junkyardify.py
if errorlevel 1 goto fail

echo Checking remaining STL dependencies...
python build-utils\junkyard\junkyardify.py --check

if %RUN_CLAUDE%==0 goto done

where claude >nul 2>nul
if errorlevel 1 (
    echo claude CLI not found. Run "/junkyard-sync" from Claude Code in this directory.
    goto done
)

if %HEADLESS%==1 (
    claude -p "/junkyard-sync"
) else (
    claude "/junkyard-sync"
)
goto done

:fail
popd
endlocal
exit /b 1

:done
popd
endlocal
exit /b 0
