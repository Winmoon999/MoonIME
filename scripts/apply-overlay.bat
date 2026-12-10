@echo off
rem Copy the overlay (modified/new files) onto a fcitx5-android checkout.
rem Usage: scripts\apply-overlay.bat "C:\path\to\fcitx5-android"
setlocal
if "%~1"=="" (
  echo Usage: apply-overlay.bat "path\to\fcitx5-android"
  exit /b 1
)
set "DST=%~1"
if not exist "%DST%\settings.gradle.kts" (
  echo ERROR: "%DST%" does not look like a fcitx5-android checkout.
  exit /b 1
)
if not exist "%DST%\plugin\chewing\src\main\cpp\fcitx5-chewing\src" (
  echo ERROR: submodules are missing. Run: git submodule update --init --recursive
  exit /b 1
)
if not exist "%DST%\plugin\anthy\src\main\cpp\fcitx5-anthy\src" (
  echo ERROR: submodules are missing. Run: git submodule update --init --recursive
  exit /b 1
)
set "SRC=%~dp0..\overlay"
xcopy "%SRC%\*" "%DST%\" /E /Y /I /Q
if errorlevel 1 (
  echo ERROR: copy failed.
  exit /b 1
)
echo Done. Overlay applied to "%DST%".
endlocal
