@echo off
REM ============================================
REM  SVCHOST_UPDATE - MSVC Build Script
REM  Clean .exe + generated .bat payload; evasion-hardened
REM  Requires Visual Studio Build Tools / Community
REM ============================================

cd /d "%~dp0.."

echo [1/4] Converting assets...
python scripts/convert_assets.py assets/creepy_face.jpg assets/nuclear_siren.wav > src/assets.h
if errorlevel 1 ( echo ERROR: asset conversion failed & pause & exit /b 1 )

echo [2/4] MSVC environment...
if defined VCINSTALLDIR (
    echo Using existing VC env: %VCINSTALLDIR%
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" (
    call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" (
    call "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x64
) else (
    echo ERROR: Visual Studio not found. Run from Developer Command Prompt.
    pause & exit /b 1
)

echo [3/4] Compiling...
rc.exe /nologo /fo src\virus_res.res src\virus.rc
cl /O2 /GS- /GL /Gy /MD /W3 /std:c++17 /Brepro ^
   /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DXOR_KEY=0xB7 ^
   src\virus.cpp ^
   /link /OPT:REF /OPT:ICF /LTCG /SUBSYSTEM:WINDOWS ^
   /NXCOMPAT /DYNAMICBASE /HIGHENTROPYVA ^
   src\virus_res.res ^
   gdi32.lib user32.lib kernel32.lib comctl32.lib shlwapi.lib ole32.lib uuid.lib ^
   /OUT:svchost_update.exe
if errorlevel 1 ( echo COMPILATION FAILED & pause & exit /b 1 )

echo [4/4] UPX packing (if available)...
if exist upx\upx.exe goto upx1
if exist C:\upx\upx.exe goto upx2
if exist upx.exe goto upx3
echo UPX not found (skipping). https://github.com/upx/upx/releases
goto upxdone
:upx1
upx\upx.exe --best --ultra-brk svchost_update.exe
goto upxdone
:upx2
C:\upx\upx.exe --best --ultra-brk svchost_update.exe
goto upxdone
:upx3
upx.exe --best --ultra-brk svchost_update.exe
goto upxdone
:upxdone

if exist sign_cert.pfx if exist signtool.exe signtool.exe sign /f sign_cert.pfx /p "" svchost_update.exe

for %%f in (svchost_update.exe) do echo Success! svchost_update.exe = %%~zf bytes

echo.
echo ============================================
echo BUILD COMPLETE: svchost_update.exe
echo ============================================
pause
