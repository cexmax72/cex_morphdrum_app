@echo off
rem Usage: compila.cmd <target>     JUCE and build stay in C:\build (no spaces in the path)
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cmake -S "%~dp0.." -B C:\build\cex_morphdrum_app -G Ninja -DCMAKE_BUILD_TYPE=Release -DCEX_JUCE_DIR=C:/build/JUCE-9.0.6 >C:\build\cex_morphdrum_app.log 2>&1 || (type C:\build\cex_morphdrum_app.log & exit /b 1)
cmake --build C:\build\cex_morphdrum_app --target %1
