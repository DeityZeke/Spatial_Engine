@echo off
setlocal
cd /d "%~dp0"
set "game=build-unified\A_Simple_Little_World.exe"
if not exist "%game%" goto build
for %%s in (shared terrain geography inspection woodland grove_bins shared-bins shared-canopy terrain-bins terrain-canopy sx_bits ren.vert ren.frag) do if not exist "build-unified\%%s.spv" goto build
for %%s in (modules surface yard) do for %%f in (comp vert frag) do if not exist "build-unified\%%s.%%f.spv" goto build
if exist "build-unified\modules.cull.spv" goto play
:build
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0Build.ps1"
if errorlevel 1 goto failed
:play
"%game%" %*
if not errorlevel 1 exit /b 0
:failed
echo A Simple Little World could not start. Check the message above.
pause
exit /b 1
