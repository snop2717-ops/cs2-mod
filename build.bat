@echo off
setlocal

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo [!] vswhere.exe not found. Install Visual Studio Build Tools ^(with the C++ workload^) first:
    echo     https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022
    exit /b 1
)

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe`) do (
    set "MSBUILD=%%i"
)

if not defined MSBUILD (
    echo [!] MSBuild.exe not found. Install the "Desktop development with C++" workload.
    exit /b 1
)

echo [*] Using MSBuild: %MSBUILD%
"%MSBUILD%" "%~dp0shfolder.sln" /p:Configuration=Release /p:Platform=x64 /m /nologo /verbosity:minimal
if errorlevel 1 (
    echo [!] Build failed.
    exit /b 1
)

echo.
echo [+] Build succeeded: %~dp0x64\Release\GameOverlayRenderer64.dll
endlocal