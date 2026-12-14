@echo off
setlocal

echo [1/2] Building C++ window module...
call "%~dp0native\build.bat"
if errorlevel 1 exit /b 1

echo [2/2] Building WPF application...
dotnet build "%~dp0src\SilverPalaceTool\SilverPalaceTool.csproj" -c Release
if errorlevel 1 exit /b 1

echo [OK] Output: %~dp0src\SilverPalaceTool\bin\Release\net8.0-windows\SilverPalaceTool.exe
exit /b 0
