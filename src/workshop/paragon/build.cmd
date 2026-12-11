@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
cd /d "%~dp0"
if not defined WORKSHOP_ROOT set "WORKSHOP_ROOT=%~dp0.."
python layout.py
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++latest /O2 /W4 /WX /EHsc /MD engine_test.cpp /Fe:engine_test.exe
if not "%errorlevel%"=="0" exit /b 1
engine_test.exe
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++latest /O2 /W4 /WX /EHsc /MD /I "%WORKSHOP_ROOT%\SDK\include" /I "%WORKSHOP_ROOT%" runtime_test.cpp /Fe:runtime_test.exe
if not "%errorlevel%"=="0" exit /b 1
runtime_test.exe
if not "%errorlevel%"=="0" exit /b 1
rc /nologo /I "%WORKSHOP_ROOT%\SDK\include" /I "%WORKSHOP_ROOT%" paragon.rc
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++latest /O2 /W4 /WX /EHsc /MD /LD /I "%WORKSHOP_ROOT%\SDK\include" /I "%WORKSHOP_ROOT%" paragon.cpp paragon.res /link /OUT:d2rl-workshop-paragon.dll
