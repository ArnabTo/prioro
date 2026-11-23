@echo off
setlocal
set "BASH=C:\msys64\usr\bin\bash.exe"
if not exist "%BASH%" (
  echo MSYS2 Bash not found at %BASH%.
  echo Install MSYS2 or update the BASH path in build.bat.
  exit /b 1
)

if not exist build mkdir build

echo Building build\prioro.exe ...
"%BASH%" -lc "export PATH=/mingw64/bin:$PATH; cd /e/Code/Projects/Ongoing/Personal/prioro-group-proj; g++ -std=c++17 -O2 -DCURL_STATICLIB -static src/main.cpp $(pkg-config --static --libs libcurl) -o build/prioro.exe"
if errorlevel 1 exit /b 1
if not exist build\prioro.exe (
  echo Build failed: build\prioro.exe was not created.
  exit /b 1
)
echo OK. Run: build\prioro.exe
exit /b 0
