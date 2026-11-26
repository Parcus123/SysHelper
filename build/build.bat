@echo off
REM ============================================
REM  SVCHOST_UPDATE - Build Script (MinGW-w64)
REM  Compiles src/virus.cpp to svchost_update.exe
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

echo [2/4] Checking assets.h...
findstr /r /c:creepy_face_data .\src\assets.h >nul
if errorlevel 1 (
    echo ERROR: creepy_face_data not found in assets.h
    pause
    exit /b 1
)
findstr /r /c:nuclear_siren_data .\src\assets.h >nul
if errorlevel 1 (
    echo ERROR: nuclear_siren_data not found in assets.h
    pause
    exit /b 1
)
echo Assets OK.

echo [3/4] Compiling with MinGW-w64 (g++)...
REM Options:
REM  -O2          : Maximum optimization
REM  -s           : Strip symbols
REM  -mwindows    : GUI subsystem (no console)
REM  -static      : Static link (larger but no DLL deps)
REM  -Wl,--nxcompat -Wl,--dynamicbase : ASLR/DEP for evasion
g++ -O2 -s -mwindows -static -Wl,--nxcompat -Wl,--dynamicbase ^
    -DUNICODE -D_UNICODE ^
    src/virus.cpp ^
    -lgdi32 -luser32 -lkernel32 -lcomctl32 -lshlwapi -lgdiplus -lole32 -lwinmm -luuid ^
    -o svchost_update.exe

if errorlevel 1 (
    echo.
    echo ============================================
    echo COMPILATION FAILED
    echo ============================================
    echo Common fixes:
    echo  1. Install MinGW-w64: choco install mingw
    echo    or download from https://winlibs.com/
    echo  2. Ensure g++ is in PATH
    echo  3. For MSVC, use: build_msvc.bat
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