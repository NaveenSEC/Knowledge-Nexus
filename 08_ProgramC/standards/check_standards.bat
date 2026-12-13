@echo off
rem Compile each standard's topic with the matching MSVC switch.
rem Run from "Developer Command Prompt for VS 2022", inside the ProgramC folder:  standards\check_standards.bat
rem MSVC has no C89/C99 switch: those files are compiled with its default C mode (they are valid C11/C17 too).
setlocal
set COMMON=/nologo /W4 /utf-8 /D_CRT_SECURE_NO_WARNINGS /Iinclude standards\standalone_main.c
call :one ""          22_c89_c90 topic_22_c89_c90
call :one ""          23_c99     topic_23_c99
call :one /std:c11    24_c11     topic_24_c11
call :one /std:c17    25_c17     topic_25_c17
call :one /std:clatest 26_c23    topic_26_c23
goto :eof
:one
cl %COMMON% %~1 /DSTANDALONE_TOPIC=%3 src\%2.c /Fe:std_%2.exe /Fo:%TEMP%\ >nul && std_%2.exe | findstr /C:"checks," && echo   ^^ %2 built with %~1
exit /b
