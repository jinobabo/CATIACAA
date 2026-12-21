@echo off
rem ============================================================================
rem  Run_CATIA_HWO_R2026x_Scheme.bat  (2026-12-08)
rem  = Run_CATIA_HWO_R2026x.bat + HWO OCX Import settings
rem    HWO_OCX_CONFIG  : options  (hwo_ocx_sfd_options.txt, hwo_ocx_material_map.csv, hwo_ocx_options.txt)
rem    HWO_OCX_WORKDIR : results  (<file>_check_report.txt, _sfd_result.csv ...) inside C:\Claude so they can be reviewed
rem  Usage : double-click  -> start CATIA ;  Run_CATIA_HWO_R2026x_OCX.bat rtv -> refresh runtime view first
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

if /i "%~1"=="rtv" goto RTV
if not exist "%HWO_WS%\win_b64\code\dictionary\HWOSchemeImport.dico" goto RTV
goto RUN
:RTV
echo [1/2] mkCreateRuntimeView ...
call mkCreateRuntimeView
:RUN
echo [2/2] Starting 3DEXPERIENCE with workspace %HWO_WS% ...
echo       HWO_OCX_CONFIG=%HWO_OCX_CONFIG%
echo       HWO_SCHEME_CONFIG=%HWO_SCHEME_CONFIG%
echo       HWO_SCHEME_WORKDIR=%HWO_SCHEME_WORKDIR%
call mkrun -c "3DEXPERIENCE"
endlocal
