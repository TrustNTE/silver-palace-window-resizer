@echo off
setlocal
set "MINGW=C:\mingw64\bin"

"%MINGW%\g++.exe" -std=c++17 -O2 -shared -static-libgcc -static-libstdc++ -DNDEBUG ^
  -o SilverPalaceWindow.dll SilverPalaceWindow.cpp ^
  -luser32 -lgdi32 -lkernel32 -Wl,--out-implib,libSilverPalaceWindow.a

if errorlevel 1 (
  echo [FAILED] C++ module build failed.
  exit /b 1
)

echo [OK] SilverPalaceWindow.dll built.
exit /b 0
