@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
"C:\Program Files\CMake\bin\cmake.exe" --build "C:\Users\Deep\Documents\Default Project\ParityClip\build" --config Release --target %1
