@echo off
chcp 65001 >nul
setlocal

set SRC=%~dp0..\include\winpp
set DST=C:\Program Files\RedPanda-Cpp\mingw64\include\winpp

if not exist "%SRC%" (
  echo [x] 未找到源目录：%SRC%
  pause
  exit /b 1
)

if not exist "%DST%" (
  echo [x] 未找到注入目录：%DST%
  echo     请先运行 WinAPPSetup.exe 并勾选「注入到 IDE」
  pause
  exit /b 1
)

xcopy /E /Y /I /Q "%SRC%" "%DST%" >nul 2>&1
if errorlevel 1 (
  echo [x] 复制失败：请右键「以管理员身份运行」本脚本
  pause
  exit /b 1
)

echo [+] 已更新注入的头文件
echo     %DST%
echo.
echo 现在在 RedPanda-C++ 里重新编译即可。
pause
