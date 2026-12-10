@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64
cd /d "B:\Github\Root Defense\tmp\charm-page-sync"
cl /nologo /std:c++latest /O2 /W4 /WX /EHsc /MD verify.cpp /Fe:verify.exe
if errorlevel 1 exit /b 1
verify.exe queen-envelope.bin
