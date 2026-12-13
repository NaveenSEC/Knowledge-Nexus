@echo off
rem ---------------------------------------------------------------------------
rem Build every Visual Studio project in Knowledge-Nexus with Visual Studio 2026
rem (version 18.x, platform toolset v145) for Debug/Release x x86/x64.
rem
rem Run from the repository root in a normal cmd window (no Developer Prompt
rem needed):   build_all_vs2026.bat
rem Optional:  build_all_vs2026.bat x64 Release     (one platform/configuration)
rem ---------------------------------------------------------------------------
setlocal EnableDelayedExpansion

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo [ERROR] vswhere.exe not found. Is Visual Studio 2026 installed?
    exit /b 1
)

rem Find VS 2026 (major version 18) with the C++ workload
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -version [18.0^,19.0^) -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find MSBuild\**\Bin\MSBuild.exe`) do set "MSBUILD=%%i"
if not defined MSBUILD (
    echo [ERROR] Visual Studio 2026 with "Desktop development with C++" not found.
    exit /b 1
)
echo Using: %MSBUILD%

set "PLATFORMS=x86 x64"
set "CONFIGS=Debug Release"
if not "%~1"=="" set "PLATFORMS=%~1"
if not "%~2"=="" set "CONFIGS=%~2"

set FAILED=0
for %%P in (%PLATFORMS%) do (
    for %%C in (%CONFIGS%) do (
        echo.
        echo ===== Knowledge-Nexus.sln  %%C ^| %%P  ^(toolset v145^) =====
        "%MSBUILD%" Knowledge-Nexus.sln /m /nologo /v:minimal /t:Rebuild /p:Configuration=%%C /p:Platform=%%P /p:PlatformToolset=v145
        if errorlevel 1 (
            echo [FAIL] %%C ^| %%P
            set FAILED=1
        ) else (
            echo [ OK ] %%C ^| %%P
        )
    )
)

echo.
if !FAILED! == 0 (
    echo All builds succeeded with Visual Studio 2026 ^(v145^).
) else (
    echo Some builds FAILED - scroll up for the first error.
)
exit /b !FAILED!
