@echo off
rem Needs Visual Studio with the C++ workload. Output: bin\Batuque.exe
rem Precisa do Visual Studio com C++. Resultado: bin\Batuque.exe
setlocal
cd /d "%~dp0"
rem Windows does not replace a running .exe / O Windows nao substitui um .exe aberto
if exist bin\Batuque.exe 2>nul (>>bin\Batuque.exe (call )) || (echo Close Batuque and try again / Feche o Batuque e tente de novo & exit /b 1)
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS echo Visual Studio C++ not found / Visual Studio com C++ nao encontrado & exit /b 1
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if not exist bin mkdir bin
rc /nologo /fo bin\Batuque.res src\Batuque.rc || exit /b 1
cl /nologo /std:c++20 /O1 /GL /MT /EHsc /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX src\Batuque.cpp bin\Batuque.res /Fobin\Batuque.obj /Febin\Batuque.exe /link /LTCG /OPT:REF /OPT:ICF /SUBSYSTEM:WINDOWS /MANIFEST:EMBED WindowsApp.lib user32.lib gdi32.lib shell32.lib ole32.lib oleaut32.lib advapi32.lib comctl32.lib uxtheme.lib shcore.lib windowscodecs.lib uiautomationcore.lib oleacc.lib || exit /b 1
del bin\Batuque.obj bin\Batuque.res
