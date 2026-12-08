@echo off
title=uart download
set WORK_PATH=%~dp0
set CURR_PATH=%cd%
cd %WORK_PATH%
:start
echo,
echo      Uart Download
echo,
set /p input=please input the serial port num:
goto download
:download
echo com%input%
D:/work/personal/SICHE/006_/sfv.25_sdk/sv_sdk-2.5/sv_sdk-2.5\tools/uart_download/ImgDownUart.exe  --func 0 --port com%input% --baund 1000000 --loadram 1 --postact 1 --compare --verify --device SF32LB57X_NOR --file ImgBurnList.ini --log ImgBurn.log
if %errorlevel%==0 (
    echo Download Successful
)else (
    echo Download Failed
    echo logfile:%WORK_PATH%ImgBurn.log
)
cd %CURR_PATH%

if "%ENV_ROOT%"=="" pause

