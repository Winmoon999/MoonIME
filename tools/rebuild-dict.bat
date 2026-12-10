@echo off
rem Rebuild tsi.dat / word.dat from dict-src (needs: cargo install chewing-cli --version 0.10.3 --locked)
cd /d "%~dp0.."
set OUT=overlay\lib\fcitx5\src\main\cpp\prebuilt\chewing-dict
chewing-cli init-database -k dict-src\tsi.src "%OUT%\tsi.dat" || exit /b 1
chewing-cli init-database -k dict-src\word.src "%OUT%\word.dat" || exit /b 1
