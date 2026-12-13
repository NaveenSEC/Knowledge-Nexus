@echo off
rem Compile each C++ standard's topic with the matching MSVC switch.
rem Run from "Developer Command Prompt for VS 2022", inside the ProgramC++ folder:  standards\check_standards.bat
rem MSVC has no C++11 switch: it uses /std:c++14 (its oldest) for the C++11 file.
setlocal
set COMMON=/nologo /EHsc /W4 /utf-8 /Zc:__cplusplus /Iinclude standards\standalone_main.cpp
call :one /std:c++14     22_cpp11 topic_22_cpp11
call :one /std:c++14     23_cpp14 topic_23_cpp14
call :one /std:c++17     24_cpp17 topic_24_cpp17
call :one /std:c++20     25_cpp20 topic_25_cpp20
call :one /std:c++latest 26_cpp23 topic_26_cpp23
goto :eof
:one
cl %COMMON% %1 /DSTANDALONE_TOPIC=%3 src\%2.cpp /Fe:std_%2.exe /Fo:%TEMP%\ >nul && std_%2.exe | findstr /C:"checks," && echo   ^^ %2 built with %1
exit /b
