@echo off
setlocal EnableExtensions
cd /d "%~dp0"

rem One native x86 WinAPI build, with the static Microsoft CRT.
rem Keep win-api as a compatibility spelling of the default.
if not "%~1"=="" if /I not "%~1"=="win-api" (
    echo ERROR: Expected build.bat [win-api].
    goto :fail
)
set "ROOT=%CD%"
set "SRC_CORE=%ROOT%\src\core"
set "ERRS_LIB=%ROOT%\errs-lib"
set "SRC_WINDOWS=%ROOT%\src\windows"
set "SRC_WIN_NATIVE=%SRC_WINDOWS%\native"
set "SRC_WIN_TOOLS=%SRC_WINDOWS%\tools"
set "SRC_WIN_API=%SRC_WINDOWS%\win-api"
set "BUILD=%ROOT%\build"
set "OBJ=%BUILD%\obj"
set "APP=%BUILD%\app"
set "TOOLS=%BUILD%\tools"
set "WINAPI_RESOURCE=%OBJ%\win_api.res"
if not exist "%ERRS_LIB%\include\j_string.h" (
    echo ERROR: Initialize errs-lib with git submodule update --init --recursive.
    goto :fail
)

rem The RP1210 side is x86, so force the Visual C++ toolchain to x86.
if /I "%VSCMD_ARG_TGT_ARCH%"=="x86" goto :toolchain_ready

echo [build] Switching Visual C++ toolchain to x86...

if defined VSINSTALLDIR (
    if exist "%VSINSTALLDIR%VC\Auxiliary\Build\vcvarsall.bat" (
        call "%VSINSTALLDIR%VC\Auxiliary\Build\vcvarsall.bat" x86
        if errorlevel 1 goto :fail
        goto :toolchain_ready
    )
)

set "VSWHERE="
for /f "delims=" %%I in ('where vswhere.exe 2^>nul') do if not defined VSWHERE set "VSWHERE=%%I"
if not defined VSWHERE (
    for /f "delims=" %%I in ('dir /b /s "%ProgramFiles(x86)%\vswhere.exe" 2^>nul') do if not defined VSWHERE set "VSWHERE=%%I"
)
if not defined VSWHERE (
    echo ERROR: Could not locate the installed compiler toolchain locator.
    goto :fail
)

set "VSROOT="
for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSROOT=%%I"

if not defined VSROOT (
    echo ERROR: Could not locate the x86 C/C++ toolchain.
    goto :fail
)

call "%VSROOT%\VC\Auxiliary\Build\vcvarsall.bat" x86
if errorlevel 1 goto :fail

:toolchain_ready
if /I not "%VSCMD_ARG_TGT_ARCH%"=="x86" (
    echo ERROR: MSVC target is "%VSCMD_ARG_TGT_ARCH%", not x86.
    goto :fail
)

where cl >nul 2>nul
if errorlevel 1 (
    echo ERROR: cl.exe was not found.
    goto :fail
)

if exist "%BUILD%" rmdir /S /Q "%BUILD%"
mkdir "%OBJ%" "%APP%" "%TOOLS%"
if errorlevel 1 goto :fail

pushd "%OBJ%"
if errorlevel 1 goto :fail
echo [1/3] Compiling native WinAPI and shared C89 core...
cl /nologo /W3 /O1 /GL /Gy /Gw /GF /MT /TC /D_CRT_SECURE_NO_WARNINGS ^
    /I"%SRC_CORE%" /I"%ERRS_LIB%\include" /I"%SRC_WIN_NATIVE%" /c ^
"%SRC_WIN_NATIVE%\rp1210scan.c" ^
"%SRC_WIN_NATIVE%\rp1210_transport.c" ^
"%SRC_CORE%\j1939_transport.c" ^
"%SRC_CORE%\ct_platform.c" ^
"%ERRS_LIB%\src\j_time.c" ^
"%SRC_CORE%\clip_transfer.c" ^
"%SRC_CORE%\echo_transfer.c" ^
"%SRC_CORE%\clip_crypto.c" ^
"%SRC_CORE%\clip_cal.c" ^
"%ERRS_LIB%\src\j_endian.c" ^
"%SRC_CORE%\xcal_crc.c" ^
"%SRC_CORE%\config_store.c" ^
"%ERRS_LIB%\src\j_config.c" ^
"%ERRS_LIB%\src\j_int.c" ^
"%ERRS_LIB%\src\j_string.c" ^
"%SRC_WIN_API%\main.c"
if errorlevel 1 goto :fail_from_obj

echo [2/3] Building resources and linking WinAPI executable...
powershell.exe -NoProfile -ExecutionPolicy Bypass ^
    -File "%SRC_WIN_TOOLS%\compact-icon.ps1" ^
    -InputPath "%SRC_WINDOWS%\caltool.ico" ^
    -OutputPath "%OBJ%\compact.ico"
if errorlevel 1 goto :fail_from_obj

> "%OBJ%\win_api.rc" echo 101 ICON "compact.ico"
rc /nologo /I "%OBJ%" /fo "%OBJ%\win_api.res" "%OBJ%\win_api.rc"
if errorlevel 1 goto :fail_from_obj
link /nologo /MACHINE:X86 /SUBSYSTEM:WINDOWS ^
    /LTCG /OPT:REF /OPT:ICF /INCREMENTAL:NO /DYNAMICBASE /NXCOMPAT ^
    /OUT:"%APP%\CalibrationTransfer.exe" ^
main.obj %WINAPI_RESOURCE% ^
rp1210scan.obj rp1210_transport.obj j1939_transport.obj ^
ct_platform.obj j_time.obj clip_transfer.obj echo_transfer.obj ^
clip_crypto.obj clip_cal.obj j_endian.obj xcal_crc.obj config_store.obj j_config.obj j_int.obj j_string.obj ^
kernel32.lib user32.lib gdi32.lib comctl32.lib comdlg32.lib
if errorlevel 1 goto :fail_from_obj

echo [3/3] Building CRC utility...
cl /nologo /W3 /O1 /GL /MT /TC /D_CRT_SECURE_NO_WARNINGS /I"%SRC_CORE%" /I"%ERRS_LIB%\include" /c "%SRC_WIN_TOOLS%\crc_call.c"
if errorlevel 1 goto :fail_from_obj
link /nologo /MACHINE:X86 /LTCG /OPT:REF /OPT:ICF /DYNAMICBASE /NXCOMPAT ^
    /OUT:"%TOOLS%\crc_call.exe" crc_call.obj xcal_crc.obj j_string.obj
if errorlevel 1 goto :fail_from_obj

popd
echo Build complete:
echo   build\app\CalibrationTransfer.exe
echo   build\tools\crc_call.exe
exit /b 0

:fail_from_obj
popd
:fail
echo BUILD FAILED
exit /b 1
