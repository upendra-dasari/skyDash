@echo off
echo ========================================
echo   Bird Game - Auto Install and Build
echo ========================================

REM ---- Step 1: Download and install MSYS2 if not present ----
if not exist "C:\msys64\usr\bin\bash.exe" (
    echo MSYS2 not found. Downloading installer...
    powershell -Command "Invoke-WebRequest -Uri 'https://github.com/msys2/msys2-installer/releases/latest/download/msys2-x86_64-latest.exe' -OutFile 'msys2-installer.exe'"
    echo Installing MSYS2...
    msys2-installer.exe in --confirm-command --accept-messages --root C:/msys64
    del msys2-installer.exe
    echo MSYS2 installed.
) else (
    echo MSYS2 already installed, skipping...
)

REM ---- Step 2: Install gcc, cmake, jsoncpp, pkg-config via pacman ----
echo.
echo Installing C++ build tools...
C:\msys64\usr\bin\bash.exe -lc "pacman -Sy --noconfirm mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-jsoncpp mingw-w64-x86_64-pkg-config"

REM ---- Step 3: Install pygame using existing Windows Python ----
echo.
echo Installing pygame...
pip install pygame

REM ---- Step 4: Add MinGW to PATH for this session ----
set PATH=C:\msys64\mingw64\bin;%PATH%

REM ---- Step 5: Build the project ----
echo.
echo Building project...
if exist build rmdir /s /q build
mkdir build
cd build
cmake .. -G "MinGW Makefiles"
cmake --build .
copy bird_game.exe ..
cd ..

echo.
echo ========================================
echo   Build Complete! Run: python bird_game.py
echo ========================================
pause
