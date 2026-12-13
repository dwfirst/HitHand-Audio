@echo off
for /f "tokens=2 delims==" %%a in ('findstr "CMAKE_COMMAND:INTERNAL=" "D:\done_it_project\Hithand2\build\CMakeCache.txt"') do set CMAKE=%%a
"%CMAKE%" -S "D:\done_it_project\Hithand3" -B "D:\done_it_project\Hithand3\build" -G "Visual Studio 17 2022" -A x64
"%CMAKE%" --build "D:\done_it_project\Hithand3\build" --config Release
