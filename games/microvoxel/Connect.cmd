@echo off
call "%~dp0..\..\Play.cmd" microvoxel connect
exit /b %errorlevel%
