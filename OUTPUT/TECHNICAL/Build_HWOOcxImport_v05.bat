@echo off
rem ============================================================================
rem  Build_HWOOcxImport_v05.bat  -  RADE R2026x build of HWOOcxImport (OCX Check + OCX -> SFD Plates v05)
rem  Environment : same as Run_CATIA_HWO_R2026x.bat (tck_init + tck_profile V6R2026x_B428)
rem  Steps       : 1 unzip C:\Claude\OUTPUT\TECHNICAL\HWOOcxImport_CAA_v05.zip
rem                2 copy HWOOcxImport into the workspace C:\CAA_WS\HWO_R2026x
rem                3 mkmk -a HWOOcxImport   4 mkCreateRuntimeView
rem  Log         : C:\Claude\OUTPUT\TECHNICAL\Build_HWOOcxImport_v05_log.txt
rem ============================================================================
setlocal
set ZIP=C:\Claude\OUTPUT\TECHNICAL\HWOOcxImport_CAA_v05.zip
set LOG=C:\Claude\OUTPUT\TECHNICAL\Build_HWOOcxImport_v05_log.txt
set RADE_TCK=C:\DS\B428_RADE\win_b64\code\command\tck_init.bat
set HWO_WS=C:\CAA_WS\HWO_R2026x
set SRC=%TEMP%\HWOOcxImport_CAA_v05_src
set _MkmkMSWSDKvers=10.0.22621.0

call :MAIN > "%LOG%" 2>&1
echo.
type "%LOG%"
echo.
echo ===== Log: %LOG% =====
pause
exit /b

:MAIN
echo [%date% %time%] HWOOcxImport v05 build
if not exist "%ZIP%"      ( echo [ERROR] zip not found: %ZIP% & exit /b 1 )
if not exist "%RADE_TCK%" ( echo [ERROR] RADE not found: %RADE_TCK% & exit /b 1 )
if not exist "%HWO_WS%"   ( echo [ERROR] Workspace not found: %HWO_WS% & exit /b 1 )
tasklist /FI "IMAGENAME eq 3DEXPERIENCE.exe" 2>nul | find /I "3DEXPERIENCE.exe" >nul && ( echo [ERROR] CATIA 3DEXPERIENCE.exe is running - close CATIA first - HWOOcxCAA.dll is locked & exit /b 1 )

echo [1/4] unzip
if exist "%SRC%" rmdir /s /q "%SRC%"
powershell -NoProfile -Command "Expand-Archive -LiteralPath '%ZIP%' -DestinationPath '%SRC%' -Force"
if not exist "%SRC%\HWOOcxImport_CAA_v05\HWOOcxImport" ( echo [ERROR] unzip failed & exit /b 1 )

echo [2/4] copy framework into workspace
rem replace the previous HWOOcxImport sources (v04) by v05 - this framework folder only
if exist "%HWO_WS%\HWOOcxImport" rmdir /s /q "%HWO_WS%\HWOOcxImport"
robocopy "%SRC%\HWOOcxImport_CAA_v05\HWOOcxImport" "%HWO_WS%\HWOOcxImport" /E /NFL /NDL /NJH /NP
if errorlevel 8 ( echo [ERROR] robocopy failed & exit /b 1 )

call "%RADE_TCK%"
call tck_profile V6R2026x_B428
cd /d "%HWO_WS%"

echo [3/4] mkmk -a HWOOcxImport
call mkmk -a HWOOcxImport
if errorlevel 1 ( echo [ERROR] mkmk failed - see messages above & exit /b 1 )

echo [4/4] mkCreateRuntimeView
call mkCreateRuntimeView
if errorlevel 1 ( echo [ERROR] mkCreateRuntimeView failed & exit /b 1 )

echo.
if exist "%HWO_WS%\win_b64\code\bin\HWOOcxCAA.dll"  ( echo [OK] HWOOcxCAA.dll ) else ( echo [CHECK] HWOOcxCAA.dll not found in win_b64\code\bin )
if exist "%HWO_WS%\win_b64\code\dictionary\HWOOcxImport.dico" ( echo [OK] dictionary ) else ( echo [CHECK] dictionary not in runtime view )
echo [%date% %time%] BUILD DONE
exit /b 0
