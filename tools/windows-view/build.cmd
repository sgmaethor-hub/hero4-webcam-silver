@echo off
setlocal
cd /d "%~dp0"
cl.exe /nologo /W4 /WX /EHsc /std:c++17 /O2 /MT /utf-8 /permissive- /DUNICODE /D_UNICODE /guard:cf view.cpp /Fe:HERO4-Live.exe /link /SUBSYSTEM:WINDOWS /DYNAMICBASE /NXCOMPAT /guard:cf ole32.lib user32.lib gdi32.lib mfuuid.lib mfplat.lib mf.lib mfreadwrite.lib
if errorlevel 1 exit /b 1
HERO4-Live.exe --selftest
if errorlevel 1 (
    type decoder-test.txt
    exit /b 1
)
type decoder-test.txt
findstr /c:"PASS 24 decoded" decoder-test.txt >nul
exit /b %errorlevel%
