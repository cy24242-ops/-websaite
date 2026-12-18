@echo off
setlocal
rem Normalize duplicate Path/PATH entries because MSBuild rejects them.
set "ORIGINAL_PATH=%PATH%"
set "Path="
set "PATH=%ORIGINAL_PATH%"
call "C:\Program Files\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat" -arch=x64
if errorlevel 1 exit /b %errorlevel%
set "PATH=C:\Program Files\Microsoft Visual Studio\18\Insiders\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;C:\Program Files\OpenRTM-aist\2.1.0\bin;C:\Program Files\OpenRTM-aist\2.1.0\omniORB\4.3.4_vc16\bin\x86_win32;%PATH%"
cmake --fresh -S "%~dp0." -B "%~dp0build" -G "Visual Studio 18 2026" -A x64 -DOpenRTM_DIR="C:\Program Files\OpenRTM-aist\2.1.0\bin\vc16" -DOPENRTM_DIR="C:\Program Files\OpenRTM-aist\2.1.0" -DRTM_VC_VER=vc16 -DOpenCV_DIR="C:\Program Files\OpenRTM-aist\2.1.0\OpenCV4.13.0\x64\vc16\lib"
if errorlevel 1 exit /b %errorlevel%
cmake --build "%~dp0build" --config Debug
exit /b %errorlevel%
