@echo off
setlocal

rem Always build the files in this script's own folder.
pushd "%~dp0"
if errorlevel 1 exit /b 1

call "D:\VStudio\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 (popd & exit /b 1)

if not exist build mkdir build

cl /nologo /std:c11 /W4 /WX /I. /Fe:build\button_led_tests.exe /Fo:build\ ^
    button.c led.c tests\test_button_led.c
if errorlevel 1 (popd & exit /b 1)

build\button_led_tests.exe
set "RESULT=%errorlevel%"
if not "%RESULT%"=="0" (popd & exit /b %RESULT%)

cl /nologo /std:c11 /W4 /WX /I. /Fe:build\button_led_demo.exe /Fo:build\ ^
    button.c led.c main.c
if errorlevel 1 (popd & exit /b 1)

echo.
echo ---- PC simulation demo ----
build\button_led_demo.exe
if errorlevel 1 set "RESULT=1"

popd
exit /b %RESULT%
