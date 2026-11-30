@echo off
rem Sign a Windows installer with a code-signing certificate.
rem Requires SONOLUMI_CERT_PATH and SONOLUMI_CERT_PASSWORD in the environment.
if "%SONOLUMI_CERT_PATH%"=="" (echo SONOLUMI_CERT_PATH is not set & exit /b 1)
if "%SONOLUMI_CERT_PASSWORD%"=="" (echo SONOLUMI_CERT_PASSWORD is not set & exit /b 1)
if "%~1"=="" (echo Usage: sign_windows.cmd ^<installer.exe^> & exit /b 1)
signtool sign /f "%SONOLUMI_CERT_PATH%" /p "%SONOLUMI_CERT_PASSWORD%" /tr http://timestamp.digicert.com /td sha256 /fd sha256 "%~1"
if errorlevel 1 (echo Signing failed & exit /b 1)
echo Signed %~1
