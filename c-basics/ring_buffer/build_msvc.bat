@echo off
setlocal

rem Always build the files in this script's own folder.
pushd "%~dp0"
if errorlevel 1 exit /b 1

call "D:\VStudio\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 (popd & exit /b 1)

if not exist build mkdir build

cl /nologo /std:c11 /W4 /WX /I. /Fe:build\ring_buffer_test.exe /Fo:build\ ^
    ring_buffer.c tests\test_ring_buffer.c
if errorlevel 1 (popd & exit /b 1)

build\ring_buffer_test.exe
set "RESULT=%errorlevel%"
popd
exit /b %RESULT%
