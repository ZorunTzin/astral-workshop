@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
cd /d "B:\Github\Root Defense\tmp\charm-page-sync"
rc /nologo /I "B:\Github\reimagined-workshop\src\workshop\SDK\include" page_sync.rc
if errorlevel 1 exit /b 1
cl /nologo /std:c++latest /O2 /W4 /WX /EHsc /MD /LD /I "B:\Github\reimagined-workshop\src\workshop\SDK\include" page_sync.cpp page_sync.res /link /OUT:d2rl-workshop-charm-page-sync.dll
