@echo off
setlocal EnableExtensions
cd /d "%~dp0"

rem Request elevation on Windows when PowerShell is available.
where powershell >nul 2>&1
if not errorlevel 1 (
    net session >nul 2>&1
    if errorlevel 1 (
        powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
        exit /b
    )
)

set "REG32=%SystemRoot%\System32\regsvr32.exe"
if exist "%SystemRoot%\SysWOW64\regsvr32.exe" set "REG32=%SystemRoot%\SysWOW64\regsvr32.exe"

set "FAILED=0"
for %%F in (MSCOMCTL.OCX MSCOMCT2.OCX tabctl32.ocx MSSTDFMT.DLL SalaatTime.dll) do (
    echo Registering %%F...
    "%REG32%" /s "%~dp0%%F"
    if errorlevel 1 (
        echo Failed to register %%F
        set "FAILED=1"
    )
)

echo.
if "%FAILED%"=="1" (
    echo Some components could not be registered.
    echo Right-click Register.bat and choose "Run as administrator".
) else (
    echo Components registered successfully.
    echo You can now run SalaatTime.exe from this folder.
    echo If you move this folder, run Register.bat again.
)
echo.
pause
