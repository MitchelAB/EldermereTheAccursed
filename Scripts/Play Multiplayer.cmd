@echo off
setlocal
cd /d "%~dp0"
if not exist "Profiles" mkdir "Profiles"
start "" "%~dp0Windows\EldermereTheAccursed\Binaries\Win64\EldermereTheAccursed.exe" /Game/Valemere/L_ValemereStudy -PrivatePreview -NoSplash -UserDir="%~dp0Profiles"
endlocal
