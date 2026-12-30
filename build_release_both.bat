@echo off
rem Build both x64 release artifacts (portable + installer) without pausing:
rem   release\<VERSION>\voidImageViewer.exe
rem   release\<VERSION>\voidImageViewer-Setup.exe
setlocal

set ROOT=%~dp0
for /f "usebackq tokens=3" %%v in (`findstr /b /c:"!define VERSION " "%ROOT%nsis\version.nsh"`) do set VER=%%~v
if not defined VER (
    echo Failed to read VERSION from nsis\version.nsh
    exit /b 1
)

set VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe
if not exist "%VSWHERE%" (
    echo vswhere.exe not found; is Visual Studio installed?
    exit /b 1
)

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VS_PATH=%%i
if not defined VS_PATH (
    echo No Visual Studio with C++ tools found.
    exit /b 1
)

call "%VS_PATH%\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul

echo === Build Release^|x64 ===
msbuild "%ROOT%vs2026\voidImageViewer.sln" /t:Rebuild /p:Configuration=Release /p:Platform=x64 /m /v:m /nologo
if errorlevel 1 goto fail

set OUTDIR=%ROOT%release\%VER%
if not exist "%OUTDIR%" mkdir "%OUTDIR%"
copy /y "%ROOT%vs2026\x64\Release\voidImageViewer.exe" "%OUTDIR%\voidImageViewer.exe" >nul
if errorlevel 1 goto fail

set MAKENSIS=
where makensis.exe >nul 2>&1
if not errorlevel 1 set MAKENSIS=makensis.exe
if not defined MAKENSIS if exist "%ProgramFiles(x86)%\NSIS\makensis.exe" set MAKENSIS=%ProgramFiles(x86)%\NSIS\makensis.exe
if not defined MAKENSIS if exist "%ProgramFiles%\NSIS\makensis.exe" set MAKENSIS=%ProgramFiles%\NSIS\makensis.exe
if not defined MAKENSIS (
    echo makensis.exe not found; install NSIS to build voidImageViewer-Setup.exe
    goto fail
)

echo === Package voidImageViewer-Setup.exe (x64, auto OS language) ===
pushd "%ROOT%nsis"
"%MAKENSIS%" /V2 /DVS_VERSION=vs2026 /DBUILD_CONFIG=Release installer.nsi
set NSIS_ERR=%ERRORLEVEL%
popd
if not "%NSIS_ERR%"=="0" goto fail

echo BUILD OK -^> %OUTDIR%
dir /b "%OUTDIR%"
exit /b 0

:fail
echo BUILD FAILED
exit /b 1
