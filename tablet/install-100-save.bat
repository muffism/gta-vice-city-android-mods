@echo off
rem Copies the 100% save into the game's save folder (slot 4). Never overwrites an existing slot 4.
set "DOCS="
for /f "tokens=2,*" %%a in ('reg query "HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\Shell Folders" /v Personal 2^>nul ^| find "Personal"') do set "DOCS=%%b"
if "%DOCS%"=="" set "DOCS=%USERPROFILE%\Documents"
set "D=%DOCS%\GTA Vice City User Files"
if not exist "%D%" mkdir "%D%"
if exist "%D%\GTAVCsf4.b" (
  echo Slot 4 already has a save - not overwriting it.
) else (
  copy "%~dp0save-100\GTAVCsf4.b" "%D%\" >nul && echo 100%% save copied to slot 4: "%D%"
)
pause
