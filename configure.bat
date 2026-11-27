@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
"C:\Program Files\CMake\bin\cmake.exe" -S "C:\Users\Deep\Documents\Default Project\ParityClip" -B "C:\Users\Deep\Documents\Default Project\ParityClip\build" -G Ninja -DCMAKE_BUILD_TYPE=Release
