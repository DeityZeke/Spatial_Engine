@echo off
setlocal
cd /d "%~dp0"
if exist "build\spatial_server.exe" goto ready
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0Build.ps1"
if errorlevel 1 goto failed
:ready
set "slots=%LOCALAPPDATA%\SpatialEngine\Saves\Terrain"
if defined SPATIAL_SAVE_DIR set "slots=%SPATIAL_SAVE_DIR%\Terrain"
echo Local server. The first client can save, load, pause and step.
echo Press F5 in that client to save. Use F9 to restore. Ctrl+C stops the server.
"build\spatial_server.exe" --allow-admin --save "%slots%\dedicated.srv" %*
if not errorlevel 1 exit /b 0
:failed
echo The server stopped with an error. Check the message above.
pause
exit /b 1
