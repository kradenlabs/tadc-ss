@echo off
setlocal
cd /d "%~dp0"
if exist C:\msys64\mingw64\bin\g++.exe set "PATH=C:\msys64\mingw64\bin;%PATH%"
g++ -std=c++17 -O3 -Wall -static -s ..\render\world.cpp -o tadc-world.exe
exit /b %errorlevel%
