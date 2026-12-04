@echo off
rem ---------------------------------------------------------------------------
rem  Double-click this file to build (if needed) and run the Bank Token System.
rem ---------------------------------------------------------------------------
cd /d "%~dp0"

if not exist bank.exe (
    echo Building bank.exe ...
    g++ -std=c++11 -static -o bank.exe main.cpp
    if errorlevel 1 (
        echo.
        echo Build failed. Make sure g++ is installed and in PATH.
        pause
        exit /b 1
    )
)

bank.exe
echo.
pause
