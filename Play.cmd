@echo off
setlocal
cd /d "%~dp0"
set "game=microvoxel"
if /I "%~1"=="traditional_3d" set "game=traditional_3d"
if not exist "build\%game%.exe" goto build
for %%s in (embedded host connect) do if /I "%~2"=="%%s" if not exist "build\shared.spv" goto build
if /I "%~2"=="geography" if not exist "build\geography.spv" goto build
if /I "%~2"=="assets" if not exist "build\inspection.spv" goto build
if /I "%~2"=="assets" if not exist "build\surface.comp.spv" goto build
if /I "%~2"=="assets" if not exist "build\surface.vert.spv" goto build
if /I "%~2"=="assets" if not exist "build\surface.frag.spv" goto build
if /I "%~2"=="yard" for %%s in (comp vert frag) do if not exist "build\yard.%%s.spv" goto build
if /I "%~2"=="sculpt" for %%s in (comp vert frag) do if not exist "build\yard.%%s.spv" goto build
if /I "%~2"=="sculpt-tree" for %%s in (comp vert frag) do if not exist "build\yard.%%s.spv" goto build
if /I "%~2"=="sculpt-tree-g2" for %%s in (comp vert frag) do if not exist "build\yard.%%s.spv" goto build
for %%m in (modular-cabin modular-village night-village wall-trial) do if /I "%~2"=="%%m" for %%s in (comp vert frag cull) do if not exist "build\modules.%%s.spv" goto build
if exist "build\woodland.spv" goto play
:build
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0Build.ps1"
if errorlevel 1 goto failed
:play
set "scenario="
if /I "%~2"=="copper" set "scenario=--copper"
if /I "%~2"=="afterheat" set "scenario=--afterheat"
if /I "%~2"=="forge" set "scenario=--forge"
if /I "%~2"=="range" set "scenario=--range"
if /I "%~2"=="village" set "scenario=--village"
if /I "%~2"=="assets" set "scenario=--assets"
if /I "%~2"=="yard" set "scenario=--yard"
if /I "%~2"=="sculpt" set "scenario=--sculpt"
if /I "%~2"=="sculpt-tree" set "scenario=--sculpt-tree"
if /I "%~2"=="sculpt-tree-g2" set "scenario=--sculpt-tree-g2"
if /I "%~2"=="modular-cabin" set "scenario=--modular-cabin"
if /I "%~2"=="modular-village" set "scenario=--modular-village"
if /I "%~2"=="night-village" set "scenario=--night-village"
if /I "%~2"=="wall-trial" set "scenario=--wall-trial"
if /I "%~2"=="draft" set "scenario=--draft"
if /I "%~2"=="wood-fire" set "scenario=--wood-fire"
if /I "%~2"=="air-lab" set "scenario=--air-lab"
if /I "%~2"=="mechanical-lab" set "scenario=--mechanical-lab"
if /I "%~2"=="pipe-lab" set "scenario=--pipe-lab"
if /I "%~2"=="lever-lab" set "scenario=--lever-lab"
if /I "%~2"=="sluice-lab" set "scenario=--sluice-lab"
if /I "%~2"=="waterwheel-lab" set "scenario=--waterwheel-lab"
if /I "%~2"=="governor-lab" set "scenario=--governor-lab"
if /I "%~2"=="spill-lab" set "scenario=--spill-lab"
if /I "%~2"=="terrain" set "scenario=--terrain"
if /I "%~2"=="embedded" set "scenario=--embedded"
if /I "%~2"=="host" set "scenario=--host"
if /I "%~2"=="connect" set "scenario=--connect"
if /I "%~2"=="geography" set "scenario=--geography"
if /I "%~2"=="natural-water-lab" set "scenario=--natural-water-lab"
if /I "%~2"=="traction-lab" set "scenario=--traction-lab"
if /I "%~2"=="impact-lab" set "scenario=--impact-lab"
if /I "%~2"=="block-lab" set "scenario=--block-lab"
if /I "%~2"=="mill-lab" set "scenario=--mill-lab"
if /I "%~2"=="yaw-lab" set "scenario=--yaw-lab"
if /I "%~2"=="sail-lab" set "scenario=--sail-lab"
if /I "%~2"=="cross-lab" set "scenario=--cross-lab"
if /I "%~2"=="peg-lab" set "scenario=--peg-lab"
if /I "%~2"=="train-lab" set "scenario=--train-lab"
if /I "%~2"=="contact-lab" set "scenario=--contact-lab"
if /I "%~2"=="gear-lab" set "scenario=--gear-lab"
"build\%game%.exe" %scenario%
if not errorlevel 1 exit /b 0
:failed
echo Could not build or run the clearing. See the message above.
pause
exit /b 1
