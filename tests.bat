@echo off
rem Avant : set JENGA=C:\Outils\NKCode\tools\jenga.cmd
call "%JENGA%" build --config Debug
if errorlevel 1 exit /b 1
Build\Bin\Debug-Windows\Tests\Tests.exe
