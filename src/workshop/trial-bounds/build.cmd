@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
cd /d "%~dp0"
if not defined WORKSHOP_ROOT set "WORKSHOP_ROOT=%~dp0.."
set "SDK=%WORKSHOP_ROOT%\SDK\include"
cl /nologo /std:c++latest /W4 /WX /O2 /EHsc /MD bounds_test.cpp /Fe:bounds_test.exe
if not "%errorlevel%"=="0" exit /b 1
bounds_test.exe
if not "%errorlevel%"=="0" exit /b 1
rc /nologo /I "%SDK%" bounds.rc
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++latest /W4 /WX /O2 /EHsc /MD /LD /I "%SDK%" bounds.cpp bounds.res /link /OUT:d2rl-workshop-trial-bounds.dll
