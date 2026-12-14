@echo off
setlocal

echo [1/2] Building C++ window module...
call "%~dp0native\build.bat"
if errorlevel 1 exit /b 1

echo [2/2] Publishing self-contained single-file exe...
dotnet publish "%~dp0src\SilverPalaceTool\SilverPalaceTool.csproj" -c Release -r win-x64 --self-contained true -p:PublishSingleFile=true -p:IncludeNativeLibrariesForSelfExtract=true -p:EnableCompressionInSingleFile=true -p:DebugType=none -o "%~dp0publish"
if errorlevel 1 exit /b 1

echo [OK] %~dp0publish\SilverPalaceTool.exe
exit /b 0
