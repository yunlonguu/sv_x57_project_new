@echo off
setlocal
where python >nul 2>nul
if errorlevel 1 (
    echo Python 3 is required. Activate the SiFli SDK environment first.
    exit /b 1
)
python "%~dp0prepare_resources.py" %*
exit /b %errorlevel%
