@echo off
rem ============================================================================
rem  Run_CATIA_HWO_R2026x_Midship.bat  (2026-12-09, v02.2: HWO_MID_BILGE switch)
rem  = Run_CATIA_HWO_R2026x_Scheme.bat (OCX + Scheme settings kept) + HWO Midship settings
rem    HWO_MID_CONFIG  : hwo_mid_options.txt, hwo_mid_section_map.csv, hwo_mid_material_map.csv
rem    HWO_MID_WORKDIR : results HWO_MID_<tag>_{report.txt, plan.csv, buildplan.json, scantling.csv} + last spec
rem  First-run switches (no rebuild) : remove "rem" in front of a line below, see README 5
rem  Usage : double-click -> start CATIA ;  Run_CATIA_HWO_R2026x_Midship.bat rtv -> refresh runtime view first
rem ============================================================================
setlocal
set RADE_TCK=C:\DS\B428_RADE\win_b64\code\command\tck_init.bat
set HWO_WS=C:\CAA_WS\HWO_R2026x
set _MkmkMSWSDKvers=10.0.22621.0
if not exist "%RADE_TCK%" ( echo [ERROR] RADE not found: %RADE_TCK% & pause & exit /b 1 )
if not exist "%HWO_WS%" ( echo [ERROR] Workspace not found: %HWO_WS% & pause & exit /b 1 )
call "%RADE_TCK%"
call tck_profile V6R2026x_B428
cd /d "%HWO_WS%"

set HWO_STAIR_WORKDIR=C:\CAA_WS\HWOStairGen_params
set HWO_OCX_CONFIG=C:\Claude\OUTPUT\TECHNICAL\HWOOcxImport_params
set HWO_OCX_WORKDIR=C:\Claude\OUTPUT\ANALYSIS\OCX_Run
if not exist "%HWO_OCX_WORKDIR%" mkdir "%HWO_OCX_WORKDIR%"
set HWO_SCHEME_CONFIG=C:\Claude\OUTPUT\TECHNICAL\HWOSchemeImport_params
set HWO_SCHEME_WORKDIR=C:\Claude\OUTPUT\ANALYSIS\Scheme_Run
if not exist "%HWO_SCHEME_WORKDIR%" mkdir "%HWO_SCHEME_WORKDIR%"
set HWO_MID_CONFIG=C:\Claude\OUTPUT\TECHNICAL\HWOMidshipGen_params
set HWO_MID_WORKDIR=C:\Claude\OUTPUT\ANALYSIS\Midship_Run
if not exist "%HWO_MID_WORKDIR%" mkdir "%HWO_MID_WORKDIR%"

rem ---- HWO Midship first-run switches (README 5) ----
rem set HWO_MID_BILGE=cylinder
rem set HWO_MID_LIMIT_SIGN=-1
rem set HWO_MID_THROW_SIGN=-1
rem set HWO_MID_CONTOUR=polyline
rem set HWO_MID_WEB_CONCAVE=1
rem set HWO_MID_OPENING_MODE=2
rem set HWO_MID_KEEP_FAILED=1

if /i "%~1"=="rtv" goto RTV
if not exist "%HWO_WS%\win_b64\code\dictionary\HWOMidshipGen.dico" goto RTV
goto RUN
:RTV
echo [1/2] mkCreateRuntimeView ...
call mkCreateRuntimeView
:RUN
echo [2/2] Starting 3DEXPERIENCE with workspace %HWO_WS% ...
echo       HWO_MID_CONFIG=%HWO_MID_CONFIG%
echo       HWO_MID_WORKDIR=%HWO_MID_WORKDIR%
call mkrun -c "3DEXPERIENCE"
endlocal
