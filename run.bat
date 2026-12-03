@echo off
cd /d "%~dp0"
FURNITURE_EXHIBITION.exe
set "APP_EXIT_CODE=%ERRORLEVEL%"
if not "%APP_EXIT_CODE%"=="0" (
    echo.
    echo Application failed with exit code %APP_EXIT_CODE%.
    echo Keep the assets and shaders folders beside the executable.
    pause
)
exit /b %APP_EXIT_CODE%
