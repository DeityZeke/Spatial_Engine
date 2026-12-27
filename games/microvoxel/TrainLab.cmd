@echo off
call "%~dp0..\..\Play.cmd" microvoxel train-lab
exit /b %errorlevel%
