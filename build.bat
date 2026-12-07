@echo off
set MINGW=C:\Users\tonyt\scoop\apps\mingw\15.2.0-rt_v13-rev1
%MINGW%\bin\gcc.exe -std=c11 -Wall -DNCURSES_STATIC -I%MINGW%\opt\include\ncursesw -I%MINGW%\opt\include -o play.exe src\main.c -L%MINGW%\opt\lib -lncursesw
if %errorlevel% neq 0 (
    echo Compilation failed!
) else (
    echo Build successful! Run play.exe to start.
)
