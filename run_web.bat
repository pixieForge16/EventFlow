@echo off
echo ====================================================
echo         EventFlow Web Application Server
echo ====================================================
echo Starting Node.js backend server...
echo Pointing to database: %~dp0data
echo.
cd /d "%~dp0web"
node server.js
pause
