@echo off
rem ============================================================================
rem  Run_CATIA_HWO_R2026x.bat
rem  Start 3DEXPERIENCE (R2026x) WITH the HWO CAA runtime view
rem  (HWOStairGen / HWOCAA add-ins -> "HWO Steel Outfitting" toolbar etc.)
rem
rem  Environment : same as RADE_HWO_R2026x.bat (tck_init + tck_profile V6R2026x_B428)
rem  Workspace   : C:\CAA_WS\HWO_R2026x   (prereq C:\DS\B428)
rem  Launch      : mkrun -c "3DEXPERIENCE"  (CAA doc CAADocRunSample: mkCreateRuntimeView
rem                + mkrun, then type 3DEXPERIENCE)
rem
rem  Usage       : double-click            -> start CATIA
rem                Run_CATIA_HWO_R2026x.bat rtv  -> refresh runtime view first
rem                                                (after a new build / resource change)
rem  NOTE        : starting CATIA from the normal desktop shortcut does NOT load
rem                the HWO add-ins.
rem ============================================================================
setlocal

set RADE_TCK=C:\DS\B428_RADE\win_b64\code\command\tck_init.bat
set HWO_WS=C:\CAA_WS\HWO_R2026x

rem --- same SDK override as RADE_HWO_R2026x.bat
set _MkmkMSWSDKvers=10.0.22621.0

if not exist "%RADE_TCK%" (
  echo [ERROR] RADE not found: %RADE_TCK%
  pause & exit /b 1
)
if not exist "%HWO_WS%" (
  echo [ERROR] Workspace not found: %HWO_WS%
  pause & exit /b 1
)

call "%RADE_TCK%"
call tck_profile V6R2026x_B428
cd /d "%HWO_WS%"

rem --- side files for the stair command (hwo_stair_sections.csv)
set HWO_STAIR_WORKDIR=C:\CAA_WS\HWOStairGen_params

rem --- optional: CAA traces in this console (remove "rem" to enable)
rem set CNEXTOUTPUT=CONSOLE

rem --- refresh runtime view on request, or if it was never created
if /i "%~1"=="rtv" goto RTV
if not exist "%HWO_WS%\win_b64\code\dictionary\HWOStairGen.dico" goto RTV
goto RUN

:RTV
echo [1/2] mkCreateRuntimeView ...
call mkCreateRuntimeView
if errorlevel 1 (
  echo [ERROR] mkCreateRuntimeView failed. Check the build in RADE_HWO_R2026x.bat.
  pause & exit /b 1
)

:RUN
echo [2/2] Starting 3DEXPERIENCE with workspace %HWO_WS% ...
echo       (keep this window open while CATIA is running)
call mkrun -c "3DEXPERIENCE"

endlocal
