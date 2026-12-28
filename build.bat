@echo off
rem Builds both programs. Needs MinGW (g++ and windres) in PATH.
cd /d "%~dp0"
windres app.rc -O coff -o app.o || exit /b 1
g++ -std=c++11 -Wall -static billsplitter_ui.cpp app.o -o BillSplitterUI.exe -mwindows -lcomctl32 || exit /b 1
g++ -std=c++11 -Wall -static billsplitter.cpp -o billsplitter.exe || exit /b 1
del app.o
echo Done. Open BillSplitterUI.exe
