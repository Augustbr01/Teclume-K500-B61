@echo off
rem Gera "Luzes do teclado.exe" na pasta de cima. Com um nome depois do comando, gera com esse nome.
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
set "SAIDA=%~1"
if "%SAIDA%"=="" set "SAIDA=..\Luzes do teclado.exe"
set "OBJ=%TEMP%\luzes-obj"
if not exist "%OBJ%" mkdir "%OBJ%"
rc /nologo /fo"%OBJ%\luzes.res" tela\luzes.rc || exit /b 1
cl /nologo /MP /std:c++20 /utf-8 /EHsc /O2 /W4 /MT /I. /DUNICODE /D_UNICODE /DNOMINMAX /D_WIN32_WINNT=0x0A00 /Fo"%OBJ%\\" main.cpp motor.cpp conferir*.cpp nucleo\*.cpp entrada\*.cpp saida\*.cpp mapeador\*.cpp tela\*.cpp /Fe"%SAIDA%" /link "%OBJ%\luzes.res" /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib comdlg32.lib advapi32.lib ole32.lib setupapi.lib hid.lib d3d11.lib dxgi.lib d2d1.lib dwrite.lib dwmapi.lib wtsapi32.lib windowscodecs.lib shcore.lib windowsapp.lib
