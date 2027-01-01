@echo off
setlocal
set "app=%~dp0build-unified\voxel_object.exe"
if exist "%app%" if exist "%~dp0build-unified\voxel_blender.py" goto launch
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0tools\voxel_build.ps1"
if errorlevel 1 exit /b 1
set "app=%~dp0build-voxel-tool\voxel_object.exe"
:launch
"%app%" %*
exit /b %ERRORLEVEL%
