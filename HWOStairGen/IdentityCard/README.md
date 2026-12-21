HWOStairGen (v02-R2026x build)
==============================
Source : HWOStairGen_CAA_v02_SDD.zip (caa/HWOStairGen.edu, 2026-11-02)

Changes for the R2026x build (2026-12-03)
- Framework renamed HWOStairGen (codeFramework IdentityCard, RADE template root element)
- HWOStairCore.m merged into HWOStairCAA.m (pure C++ planner, no DLL export macros needed)
- CNext moved into runtime-data module HWOStairGenRsc.m, dico renamed HWOStairGen.dico (+ CATIWorkbenchAddin line)
- HWOStairAddin : DataExtension + CATCreateCommandHeader + Action Bar fixed section (pattern built/run on R2026x)
- HWOStairSddNav : own implementation of the CAASddServices sample functions (no CAADoc module dependency)
- HWOStairCmd / HWOStairSddCmd : CATImplementClass added (CATDeclareClass was declared without implementation)
- test/ (offline planner, parity) unchanged : see the original zip

Side files : copy C:\CAA_WS\HWOStairGen_params\hwo_stair_sections.csv to %HWO_STAIR_WORKDIR% (else %TEMP%)

v03 (2026-12-04) : contour plates
- Plate limits : one closed contour sketch per plate (<plate id>_CTR, CATSketcherUseItf) instead of one plane per edge
  ([C] CATIStrUsePanelLimitMngt "a limit can be a curve"; [E] one closed curve = whole boundary -> check at first run)
- Plate support : one base plane per normal direction through the origin (3 planes for the default stair) + support offset
  ([C] CATIStrUsePanelSurf::GetSupportOffset; [E] + offset = along the plane normal)
- Default stair : planes 109 -> 3, + 61 contour sketches (1 per plate)
- Fallbacks (environment variables, set before mkrun) :
    HWO_STAIR_PLATE_LIMITS=planes          v02 behaviour (support plane + 1 plane per edge)
    HWO_STAIR_SUPPORT=plane                contour limits, but one support plane per plate position
    HWO_STAIR_SUPPORT_OFFSET_SIGN=-1       if the plates appear mirrored about the base planes
