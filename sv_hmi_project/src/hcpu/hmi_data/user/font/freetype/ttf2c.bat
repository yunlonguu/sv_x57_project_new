@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion

:: 本脚本所在目录（即矢量字库目录），font2c.exe 也放在此处
set "FONT_DIR=%~dp0"
set "FONT2C=%FONT_DIR%font2c.exe"

if not exist "%FONT2C%" (
    echo [错误] 未找到 font2c.exe：%FONT2C%
    echo 请将 Windows 版 font2c.exe 放到本脚本同一目录下后重试。
    pause
    exit /b 1
)

:: 进入脚本目录：font2c 会把生成的 .c 写到当前目录(即 font 目录)
pushd "%FONT_DIR%"

set "OK=0"
set "FAIL=0"

:: 遍历本目录下所有 ttf，逐个用 font2c 转成 .c
for %%f in ("%FONT_DIR%*.ttf") do (
    echo [转换] %%~nxf
    "%FONT2C%" "%%~ff"
    if errorlevel 1 (
        echo   [失败] %%~nxf
        set /a FAIL+=1
    ) else (
        set /a OK+=1
        :: 后处理：font2c 固定写入 #include "app_module.h"
        :: 但 SECTION 宏已由 lvsf_ft_reg.h(->section.h) 提供，故直接删掉该行
        set "OUT_C=%FONT_DIR%lvsf_tiny_font_%%~nf.c"
        if exist "!OUT_C!" (
            powershell -NoProfile -Command "(Get-Content '!OUT_C!' -Raw) -replace '#include\s+\""app_module.h\""\s*\r?\n', '' | Set-Content -NoNewline -Encoding utf8 '!OUT_C!'"
            echo   [后处理] 已移除 #include "app_module.h"
        )
    )
)

popd

echo.
if !OK!==0 (
    if !FAIL!==0 (
        echo 未找到需要转换的 TTF（本目录下 *.ttf）。
    ) else (
        echo 转换完成：成功 0 个，失败 !FAIL! 个。
    )
) else (
    echo 转换完成：成功 !OK! 个，失败 !FAIL! 个。
    echo .c 已输出到：%FONT_DIR%
)
pause
