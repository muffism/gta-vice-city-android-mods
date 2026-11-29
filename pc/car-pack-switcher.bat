@echo off
rem Switches Vice City to a car pack, then starts the game.
rem   play.bat deluxe   -> Vice City Deluxe cars (with Deluxe handling + extra map areas)
rem   play.bat 80s      -> 80s Atmosphere vehicles pack (original handling)
rem Both packs share the same gta3.img (all models are in it); only the index (gta3.dir),
rem the data files, car names, collisions and wheels are swapped. Takes a second.
setlocal
set "G=%~dp0.."
set "V=%~dp0%~1"
if "%~1"=="" (echo Usage: play.bat deluxe ^| 80s & pause & exit /b 1)
if not exist "%V%\models\gta3.dir" (echo Car pack "%~1" not found in %~dp0 & pause & exit /b 1)
tasklist /fi "imagename eq gta-vc.exe" | find /i "gta-vc.exe" >nul && (echo Vice City is already running - close it first. & pause & exit /b 1)
robocopy "%V%\data" "%G%\data" /MIR /NJH /NJS /NFL /NDL /NP >nul
if errorlevel 8 goto fail
robocopy "%V%\models\coll" "%G%\models\coll" /MIR /NJH /NJS /NFL /NDL /NP >nul
if errorlevel 8 goto fail
robocopy "%V%\models\generic" "%G%\models\generic" /MIR /NJH /NJS /NFL /NDL /NP >nul
if errorlevel 8 goto fail
copy /y "%V%\models\gta3.dir" "%G%\models\gta3.dir" >nul || goto fail
copy /y "%V%\TEXT\american.gxt" "%G%\TEXT\american.gxt" >nul || goto fail
echo %~1> "%~dp0current.txt"
start "" /d "%G%" "%G%\gta-vc.exe"
exit /b 0
:fail
echo Switching to "%~1" failed - nothing was started.
pause
exit /b 1
