@echo off
rem Медиасервер 2 — сборка MSVC (Developer Command Prompt x64). imgui — рядом (папка imgui, ветка docking).
setlocal
set N=..\desktop\electron\native
set I=imgui
if not exist out mkdir out
set /p VER=<VERSION
rc /nologo /i src /fo out\ms2.res src\ms2.rc || exit /b 1
cl /nologo /O2 /EHsc /std:c++17 /utf-8 /MT /DUNICODE /D_UNICODE /DNDEBUG /DMS2_VERSION=\"%VER%\" /I %I% /I %N% ^
  src\main.cpp %I%\imgui.cpp %I%\imgui_draw.cpp %I%\imgui_tables.cpp %I%\imgui_widgets.cpp ^
  %I%\backends\imgui_impl_win32.cpp %I%\backends\imgui_impl_dx11.cpp ^
  out\ms2.res /Fo:out\ /Fe:out\Mediaserver2.exe ^
  /link /SUBSYSTEM:WINDOWS d3d11.lib dxgi.lib d3dcompiler.lib user32.lib gdi32.lib ole32.lib comdlg32.lib shell32.lib winmm.lib windowscodecs.lib dwmapi.lib d2d1.lib dwrite.lib ws2_32.lib urlmon.lib iphlpapi.lib
endlocal
