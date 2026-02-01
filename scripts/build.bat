@echo off
setlocal enabledelayedexpansion

echo [INFO] Starting CAPL++ Build Process...

:: Create build directory
if not exist "%~dp0..\build\Release" mkdir "%~dp0..\build\Release"

:: ==========================================
:: 1. Try Finding GCC (g++.exe)
:: ==========================================
echo [INFO] Searching for C++ Compiler ^(g++.exe^)...

set "GPP="

:: Check PATH first
where g++ >nul 2>nul
if %errorlevel% equ 0 (
    set "GPP=g++"
    goto :found_gcc
)

:: Check Common Locations
if exist "D:\Program Files (x86)\Dev-Cpp\MinGW64\bin\g++.exe" set "GPP=D:\Program Files (x86)\Dev-Cpp\MinGW64\bin\g++.exe" & goto :found_gcc
if exist "D:\Program Files (x86)\Dev-Cpp\MinGW32\bin\g++.exe" set "GPP=D:\Program Files (x86)\Dev-Cpp\MinGW32\bin\g++.exe" & goto :found_gcc
if exist "C:\Dev-Cpp\MinGW64\bin\g++.exe" set "GPP=C:\Dev-Cpp\MinGW64\bin\g++.exe" & goto :found_gcc
if exist "C:\Dev-Cpp\MinGW32\bin\g++.exe" set "GPP=C:\Dev-Cpp\MinGW32\bin\g++.exe" & goto :found_gcc
if exist "C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\g++.exe" set "GPP=C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\g++.exe" & goto :found_gcc
if exist "C:\Program Files\Dev-Cpp\MinGW64\bin\g++.exe" set "GPP=C:\Program Files\Dev-Cpp\MinGW64\bin\g++.exe" & goto :found_gcc
if exist "C:\MinGW\bin\g++.exe" set "GPP=C:\MinGW\bin\g++.exe" & goto :found_gcc
if exist "D:\Dev-Cpp\MinGW64\bin\g++.exe" set "GPP=D:\Dev-Cpp\MinGW64\bin\g++.exe" & goto :found_gcc
if exist "D:\Dev-Cpp\MinGW32\bin\g++.exe" set "GPP=D:\Dev-Cpp\MinGW32\bin\g++.exe" & goto :found_gcc

:: If not found, skip to MSVC
goto :try_msvc

:found_gcc
echo [INFO] GCC Compiler found: !GPP!

:: Add compiler bin to PATH to ensure DLLs are found
if not "!GPP!"=="g++" (
    for %%I in ("!GPP!") do set "PATH=%%~dpI;!PATH!"
)

:: Build GUI Version (Win32 API)
echo [INFO] Compiling GUI Version (Win32 API)...
"!GPP!" -std=c++11 -o "%~dp0..\build\Release\CAPL++.exe" "%~dp0..\interpreter\src_gui\main_gui.cpp" -static-libgcc -static-libstdc++ -mwindows -lcomdlg32 -lwininet

if %errorlevel% equ 0 (
    echo [SUCCESS] C++ Build Successful ^(GCC^).
    echo [OUTPUT] %~dp0..\build\Release\CAPL++.exe
    goto :end
) else (
    echo [ERROR] GCC build failed.
    goto :end
)

:try_msvc
:: ==========================================
:: 2. Try MSVC (cl.exe)
:: ==========================================
echo [WARN] g++.exe not found. Checking for MSVC...
where cl >nul 2>nul
if %errorlevel% equ 0 (
    echo [INFO] MSVC Compiler ^(cl.exe^) found.
    
    :: Build GUI Version
    echo [INFO] Compiling GUI Version...
    cl /EHsc /Fe"..\build\Release\CAPL++.exe" "..\interpreter\src_gui\main_gui.cpp" user32.lib gdi32.lib
    
    if %errorlevel% equ 0 (
        echo [SUCCESS] C++ Build Successful ^(MSVC^).
        echo [OUTPUT] ..\build\Release\CAPL++.exe
        goto :end
    )
)

echo [ERROR] No C++ Compiler Found!
echo [ERROR] Please install Dev-C++ (MinGW) or Visual Studio (MSVC) to compile this project.
echo [ERROR] We strictly require a C++ compiler as per instructions.

:end
echo.
echo [INFO] Build script finished.
