@echo off
setlocal
cd /d "%~dp0"
cl.exe /nologo /W4 /WX /EHsc /std:c++17 /O2 /MT /utf-8 /permissive- /DUNICODE /D_UNICODE /guard:cf probe.cpp /Fe:HERO4-Test.exe /link /DYNAMICBASE /NXCOMPAT /guard:cf ole32.lib oleaut32.lib strmiids.lib mfuuid.lib mfplat.lib mf.lib mfreadwrite.lib
if errorlevel 1 exit /b 1
HERO4-Test.exe --selftest
if errorlevel 1 exit /b 1
HERO4-Test.exe --components
exit /b %errorlevel%
