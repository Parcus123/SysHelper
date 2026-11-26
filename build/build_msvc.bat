@echo off
REM ============================================
REM  SVCHOST_UPDATE - MSVC Build Script
REM  Requires: Visual Studio Build Tools / Community
REM ============================================

cd /d "%~dp0.."

echo [1/4] Converting assets to C arrays...
python scripts/convert_assets.py assets/creepy_face.jpg assets/nuclear_siren.wav > src/assets.h
if errorlevel 1 (
    echo ERROR: Failed to convert assets
    pause
    exit /b 1
)
echo Done.

echo [2/4] Setting up MSVC environment...
REM Try to find vcvarsall.bat
if defined VCINSTALLDIR (
    echo Using existing VC env: %VCINSTALLDIR%
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" (
    call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
) else if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvarsall.bat" (
    call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" (
    call "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x64
) else (
    echo ERROR: Visual Studio not found. Install Build Tools or Community.
    echo Run "Developer Command Prompt for VS" manually, then run this script.
    pause
    exit /b 1
)

echo [3/4] Compiling with MSVC (cl.exe)...
REM Options:
REM  /O2          : Maximum optimization (speed)
REM  /GS-         : Disable buffer security checks (smaller)
REM  /GL          : Whole program optimization
REM  /Gy          : Function-level linking
REM  /MD          : Dynamic CRT (smaller exe, needs VC++ redist)
REM  /SUBSYSTEM:WINDOWS : GUI app
cl /O2 /GS- /GL /Gy /MD /W3 ^
   /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN ^
   src/virus.cpp ^
   /link /OPT:REF /OPT:ICF /SUBSYSTEM:WINDOWS ^
   gdi32.lib user32.lib kernel32.lib comctl32.lib shlwapi.lib gdiplus.lib ole32.lib winmm.lib uuid.lib ^
   /OUT:svchost_update.exe

if errorlevel 1 (
    echo.
    echo ============================================
    echo COMPILATION FAILED
    echo ============================================
    echo Check errors above.
    pause
    exit /b 1
)

echo [4/4] Verifying output...
if exist svchost_update.exe (
    for %%f in (svchost_update.exe) do (
        echo Success! Executable size: %%~zf bytes
    )
) else (
    echo ERROR: svchost_update.exe not created
    exit /b 1
)

echo.
echo ============================================
echo BUILD COMPLETE
echo ============================================
echo Output: svchost_update.exe
echo.
pause