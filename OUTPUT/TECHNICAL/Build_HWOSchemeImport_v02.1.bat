@echo off
rem ============================================================================
rem  Build_HWOSchemeImport_v02.1.bat  -  RADE R2026x build of HWOSchemeImport (AM Hull Scheme Check / SFD / SDD v02.1)
rem  Environment : same as Run_CATIA_HWO_R2026x.bat (tck_init + tck_profile V6R2026x_B428)
rem  Steps       : 1 unzip C:\Claude\OUTPUT\TECHNICAL\HWOSchemeImport_CAA_v02.1.zip
rem                2 copy HWOSchemeImport into the workspace C:\CAA_WS\HWO_R2026x
rem                3 mkmk -a HWOSchemeImport   4 mkCreateRuntimeView
rem  Log         : C:\Claude\OUTPUT\TECHNICAL\Build_HWOSchemeImport_v02.1_log.txt
rem ============================================================================
setlocal
set ZIP=C:\Claude\OUTPUT\TECHNICAL\HWOSchemeImport_CAA_v02.1.zip
set LOG=C:\Claude\OUTPUT\TECHNICAL\Build_HWOSchemeImport_v02.1_log.txt
set RADE_TCK=C:\DS\B428_RADE\win_b64\code\command\tck_init.bat
set HWO_WS=C:\CAA_WS\HWO_R2026x
set SRC=%TEMP%\HWOSchemeImport_CAA_v02.1_src
set _MkmkMSWSDKvers=10.0.22621.0

call :MAIN > "%LOG%" 2>&1
echo.
type "%LOG%"
echo.
echo ===== Log: %LOG% =====
pause
exit /b

:MAIN
echo [%date% %time%] HWOSchemeImport v02.1 build
if not exist "%ZIP%"      ( echo [ERROR] zip not found: %ZIP% & exit /b 1 )
if not exist "%RADE_TCK%" ( echo [ERROR] RADE not found: %RADE_TCK% & exit /b 1 )
if not exist "%HWO_WS%"   ( echo [ERROR] Workspace not found: %HWO_WS% & exit /b 1 )
tasklist /FI "IMAGENAME eq 3DEXPERIENCE.exe" 2>nul | find /I "3DEXPERIENCE.exe" >nul && ( echo [ERROR] CATIA 3DEXPERIENCE.exe is running - close CATIA first - HWOSchemeCAA.dll is locked & exit /b 1 )

echo [1/4] unzip
if exist "%SRC%" rmdir /s /q "%SRC%"
powershell -NoProfile -Command "Expand-Archive -LiteralPath '%ZIP%' -DestinationPath '%SRC%' -Force"
if not exist "%SRC%\HWOSchemeImport_CAA_v02.1\HWOSchemeImport" ( echo [ERROR] unzip failed & exit /b 1 )

echo [2/4] copy framework into workspace
rem replace the previous HWOSchemeImport sources - this framework folder only (other frameworks untouched)
if exist "%HWO_WS%\HWOSchemeImport" rmdir /s /q "%HWO_WS%\HWOSchemeImport"
robocopy "%SRC%\HWOSchemeImport_CAA_v02.1\HWOSchemeImport" "%HWO_WS%\HWOSchemeImport" /E /NFL /NDL /NJH /NP
if errorlevel 8 ( echo [ERROR] robocopy failed & exit /b 1 )

call "%RADE_TCK%"
call tck_profile V6R2026x_B428
cd /d "%HWO_WS%"

rem v02.1: remove the old DLL first, so a failed compile cannot look like a success
if exist "%HWO_WS%\win_b64\code\bin\HWOSchemeCAA.dll" del /q "%HWO_WS%\win_b64\code\bin\HWOSchemeCAA.dll"
echo [3/4] mkmk -a HWOSchemeImport
call mkmk -a HWOSchemeImport
if errorlevel 1 ( echo [ERROR] mkmk failed - see messages above & exit /b 1 )
if not exist "%HWO_WS%\win_b64\code\bin\HWOSchemeCAA.dll" ( echo [ERROR] BUILD FAILED - HWOSchemeCAA.dll not created - see compiler errors above & exit /b 1 )

echo [4/4] mkCreateRuntimeView
call mkCreateRuntimeView
if errorlevel 1 ( echo [ERROR] mkCreateRuntimeView failed & exit /b 1 )

echo.
if exist "%HWO_WS%\win_b64\code\bin\HWOSchemeCAA.dll"  ( echo [OK] HWOSchemeCAA.dll ) else ( echo [CHECK] HWOSchemeCAA.dll not found in win_b64\code\bin )
if exist "%HWO_WS%\win_b64\code\dictionary\HWOSchemeImport.dico" ( echo [OK] dictionary ) else ( echo [CHECK] dictionary not in runtime view )
echo [%date% %time%] BUILD DONE
exit /b 0
