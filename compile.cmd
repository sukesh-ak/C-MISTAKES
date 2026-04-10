@echo off
REM
REM compile.cmd — Build all C mistake-demonstration samples (Windows)
REM
REM Usage: compile.cmd          (build all)
REM        compile.cmd clean    (remove binaries)
REM
REM Requires: gcc (MinGW / MSYS2 / TDM-GCC) on PATH
REM

setlocal enabledelayedexpansion

set CC=gcc
set CFLAGS=-Wall -Wextra -g
set OUTDIR=bin

if "%1"=="clean" goto :clean

:build
if not exist "%OUTDIR%" mkdir "%OUTDIR%"
echo Compiling all samples into %OUTDIR%\ ...

REM Non-threaded samples
for %%f in (
    01_stack_buffer_overflow
    02_heap_buffer_overflow
    06_use_after_free
    07_double_free
    08_format_string
    09_integer_overflow
) do (
    echo   %CC% %CFLAGS% -o %OUTDIR%\%%f.exe %%f.c
    %CC% %CFLAGS% -o "%OUTDIR%\%%f.exe" "%%f.c"
    if errorlevel 1 (
        echo   FAILED: %%f.c
    )
)

REM Threaded samples — POSIX versions (need -pthread with MinGW)
for %%f in (
    03_deadlock
    04_leaked_critical_section
    05_orphaned_critical_section
    10_race_condition
) do (
    echo   %CC% %CFLAGS% -pthread -o %OUTDIR%\%%f.exe %%f.c
    %CC% %CFLAGS% -pthread -o "%OUTDIR%\%%f.exe" "%%f.c"
    if errorlevel 1 (
        echo   FAILED: %%f.c
    )
)

REM Win32 CRITICAL_SECTION samples (native Windows API, no -pthread needed)
for %%f in (
    03w_deadlock_win32
    04w_leaked_critical_section_win32
    05w_orphaned_critical_section_win32
) do (
    echo   %CC% %CFLAGS% -o %OUTDIR%\%%f.exe %%f.c
    %CC% %CFLAGS% -o "%OUTDIR%\%%f.exe" "%%f.c"
    if errorlevel 1 (
        echo   FAILED: %%f.c
    )
)

echo.
echo Done. Binaries are in %OUTDIR%\
goto :eof

:clean
echo Removing %OUTDIR%\ ...
if exist "%OUTDIR%" rmdir /s /q "%OUTDIR%"
echo Done.
goto :eof
