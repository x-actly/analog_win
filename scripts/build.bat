@echo off
setlocal
set "VSBT=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
if not exist "%VSBT%\VC\Auxiliary\Build\vcvars64.bat" (
  for %%E in (Community Professional Enterprise) do (
    if exist "C:\Program Files\Microsoft Visual Studio\2022\%%E\VC\Auxiliary\Build\vcvars64.bat" (
      set "VSBT=C:\Program Files\Microsoft Visual Studio\2022\%%E"
    )
  )
)
call "%VSBT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1

set "CMAKE=%VSBT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
set "CTEST=%VSBT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe"
set "NINJA=%VSBT%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"

if not exist "%~dp0..\third_party\fpvdroid\native\dsp\video.cpp" (
  powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup_deps.ps1"
  if errorlevel 1 exit /b 1
)
if not exist "%~dp0..\third_party\imgui\imgui.cpp" (
  powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup_deps.ps1"
  if errorlevel 1 exit /b 1
)

"%CMAKE%" -S "%~dp0.." -B "%~dp0..\build" -G Ninja -DCMAKE_MAKE_PROGRAM="%NINJA%" -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_DEFAULT_CMP0141=NEW "-DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=" %*
if errorlevel 1 exit /b 1

"%CMAKE%" --build "%~dp0..\build"
if errorlevel 1 exit /b 1
