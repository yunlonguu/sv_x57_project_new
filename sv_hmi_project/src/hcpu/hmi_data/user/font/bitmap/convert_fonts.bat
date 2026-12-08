@echo off
setlocal enabledelayedexpansion

REM ============================================================
REM  LVGL font -> EPIC batch convert tool (double-click to run)
REM  output: xxx_epic.c, same format as font_MicrosoftYaHei_01_20_epic.c
REM ============================================================

REM ---- locate python ----
set "PY="
set "PYDIR=C:\Users\%USERNAME%\AppData\Local\Programs\Python"
if exist "%PYDIR%\Python38-32\python.exe" set "PY=%PYDIR%\Python38-32\python.exe"
if not defined PY (
  for /d %%D in ("%PYDIR%\Python*") do (
    if not defined PY if exist "%%D\python.exe" set "PY=%%D\python.exe"
  )
)
if not defined PY (
  py --version >nul 2>&1 && set "PY=py"
)
if not defined PY (
  python --version >nul 2>&1 && set "PY=python"
)
if not defined PY (
  echo [ERROR] Python not found. Install Python 3.x and retry.
  pause
  exit /b 1
)

cd /d "%~dp0"

REM ---- extract embedded python helper to a temp file ----
REM marker token is assembled from two parts so the full token exists only at the marker line
set "HELPER=%TEMP%\sv_conv_helper_%RANDOM%.py"
set "M1=@@@"
set "M2=PYHELPER@@@"
set "MARK=%M1%%M2%"
for /f "delims=:" %%i in ('findstr /n "%MARK%" "%~f0"') do set /a PYSKIP=%%i
more +%PYSKIP% "%~f0" > "%HELPER%"

:menu
cls
echo ============================================================
echo   LVGL font -^> EPIC batch convert tool
echo   output: xxx_epic.c  (same as font_MicrosoftYaHei_01_20_epic.c)
echo ============================================================
echo.
set /a idx=0
for %%F in (*.c) do (
  set "fn=%%F"
  set "chk=!fn:_epic.c=!"
  if /i not "!chk!"=="!fn!" (
    rem already epic, skip
  ) else (
    set /a idx+=1
    echo   !idx!. %%F
  )
)

if !idx!==0 (
  echo   No convertible .c fonts in this directory (all are *_epic.c or excluded^).
  pause
  del /q "%HELPER%" 2>nul
  exit /b 0
)

echo.
echo   0. Convert all (!idx! files)
echo.
set /p "choice=Select index (0-!idx!), or q to quit: "

if /i "!choice!"=="q" (
  del /q "%HELPER%" 2>nul
  exit /b 0
)

if "!choice!"=="0" (
  echo.
  echo ===== Converting all fonts =====
  set /a n=0
  for %%F in (*.c) do (
    set "fn=%%F"
    set "chk=!fn:_epic.c=!"
    if /i not "!chk!"=="!fn!" (
      rem skip
    ) else (
      set /a n+=1
      echo.
      echo ----- [!n!] %%F -----
      "%PY%" "%HELPER%" "%%F"
    )
  )
  echo.
  echo ===== All conversions done =====
  del /q "%HELPER%" 2>nul
  pause
  exit /b 0
)

REM single file
set "target="
set /a n=0
for %%F in (*.c) do (
  set "fn=%%F"
  set "chk=!fn:_epic.c=!"
  if /i not "!chk!"=="!fn!" (
    rem skip
  ) else (
    set /a n+=1
    if "!n!"=="!choice!" set "target=%%F"
  )
)
if defined target (
  echo.
  echo ----- Converting !target! -----
  "%PY%" "%HELPER%" "!target!"
  echo.
  del /q "%HELPER%" 2>nul
  pause
  exit /b 0
) else (
  echo Invalid selection: !choice!
  pause
  goto menu
)

exit /b 0

@@@PYHELPER@@@
import os, re, sys
sys.path.insert(0, os.getcwd())
import convert_font_to_epic as c

STD_INCLUDE = (
    "#ifdef __has_include\n"
    '    #if __has_include("lvgl.h")\n'
    "        #ifndef LV_LVGL_H_INCLUDE_SIMPLE\n"
    "            #define LV_LVGL_H_INCLUDE_SIMPLE\n"
    "        #endif\n"
    "    #endif\n"
    "#endif\n"
    "\n"
    "#ifdef LV_LVGL_H_INCLUDE_SIMPLE\n"
    '    #include "lvgl.h"\n'
    "#else\n"
    '    #include "lvgl/lvgl.h"\n'
    "#endif"
)
STD_INCLUDE_MARKER = "LV_LVGL_H_INCLUDE_SIMPLE"

def main():
    if len(sys.argv) < 2:
        print("usage: helper <input_font.c>")
        return 2
    in_path = sys.argv[1]
    if not os.path.isfile(in_path):
        print("error: input not found: %s" % in_path)
        return 2
    base = os.path.splitext(os.path.basename(in_path))[0]
    in_dir = os.path.dirname(os.path.abspath(in_path))
    out_path = os.path.join(in_dir, base + "_epic.c")

    data = open(in_path, "r", newline="", encoding="utf-8").read()
    data = data.replace("gylph_bitmap", "glyph_bitmap")

    m = re.search(r"\blv_font_t\s+(\w+)\s*=", data)
    if not m:
        print("error: cannot find font symbol in %s" % in_path)
        return 2
    symbol = m.group(1)

    gm = re.search(r"#ifndef\s+(\w+)\s*\n\s*#define\s+\1\s+1", data)
    guard = gm.group(1) if gm else None

    try:
        converted, stats = c.convert_source(data)
    except Exception as e:
        print("error: convert failed for %s: %s" % (in_path, e))
        return 2

    if STD_INCLUDE_MARKER not in converted:
        converted = re.sub(r'#include\s+"[^"]*lvgl\.h"', STD_INCLUDE, converted, count=1)

    if guard and not guard.endswith("_EPIC"):
        converted = re.sub(r"\b" + re.escape(guard) + r"\b", guard + "_EPIC", converted)
    if not symbol.endswith("_epic"):
        converted = re.sub(r"\b" + re.escape(symbol) + r"\b", symbol + "_epic", converted)

    open(out_path, "w", encoding="utf-8").write(converted)
    print("OK: %s -> %s  (%d glyphs, %dbpp->%dbpp, %d->%d bytes)" % (
        in_path, out_path, stats.glyph_count, stats.source_bpp,
        stats.epic_bpp, stats.source_bytes, stats.epic_bytes))
    return 0

if __name__ == "__main__":
    sys.exit(main())
