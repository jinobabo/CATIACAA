# CATIA R2026x — Outfitting UC Fit/Gap Deep Index (UC-01~20, excl. UC-04)

- Source: HWO_Outfitting_UseCase_명세서_P0_v3.xlsx, the HWO requirement PDFs (Claude\의장\SIL\Req from HWO\의장), and the D:\Program\Korean manual
- Created: 2026-09-24 | Output: OUTPUT\STORYBOARD_STEP\*_V3.pptx
- Legend: OOTB = standard function (Confirmed from the manual) / Partial = partly standard + development / Gap = no standard function, so the requirement is described / (Estimate) = not confirmed in the manual

## Step review result
- For all 19 UCs, the existing Storyboard V1 flow (V2 for OUT-144) matches the Excel Main Flow step for step. The flow slides are kept as they are.
- Items that exist only in the requirement documents were added to the Step slides as Fit/Gap cards.

| UC | OUT | Steps | Main manual areas (Map/topic) | Main Gaps |
|---|---|---|---|---|
| 01 | 018 | 6 | PipAdminMap (Spec/Catalog/Part Filter) | Spec Table Excel round-trip |
| 02 | 064 | 5 | PipAdminMap, PipUserMap (Part Filter) | Unified filter UI |
| 03 | 066 | 5 | PipUserMap (Routing/Edit) | Single mode for create and edit |
| 05 | 107 | 6 | StructureDesign Plate/Panel, Sketch Limit, DelDst (NC) | Offset Line, Merge PAVE, STP/DXF (Estimate) |
| 06 | 112 | 6 | Graphic Properties, Visualization filter | Auto color scheme by attribute |
| 07 | 144 | 6 | ElecLogical (Wire/IO) | I/O LIST Excel integration |
| 08 | 130+ | 10 | ElbImages/Diagram (Logical, Terminal, Template) | Auto diagram, REV/Core numbering |
| 09 | 165 | 6 | Electrical Tray (EhiImages) | Tray auto-arrangement rules |
| 10 | 169 | 7 | Cable Way / Routing | Automatic Cable Way |
| 11 | 170 | 5 | Cable Route display | Route highlight report |
| 12 | 184 | 5 | (No standard illumination function) | Illumination calculation mostly Gap |
| 13 | 192 | 4 | ComUserMap Save with Options, Save Scope, Lock, Exclusion, Local Save, CATPLMComponentChecker | HWO Pre-check, auto-correction, cause guidance |
| 14 | 193 | 5 | EXP3DBasics Robot, Robot Edit..., Snap Center/Axis, Lock Orientation, Local Axis | Fixed size, Equipment/Member mode, Align/Offset with Feature, Orient To Point, Event Point Preview |
| 15 | 195 | 5 | Cut/Copy/Paste, Paste Special, Save as Duplicate, fluidic Duplicating Instances (NewFrom/Reuse), Delete | Duplicate as default policy, dedicated Instance Copy command, Instance Tag No. |
| 16 | 223 | 8 | Space Allocation, Catalog/Part Filter, ESE | Dual-list >> << selection UI, Common/Specific rules |
| 17 | 224 | 6 | Hanger/Support, ESE | Automatic rule-based placement |
| 18 | 225 | 7 | Support Utility | Additional utilities |
| 19 | 202 | 3 | Tree Overview, Center Tree/Find, Properties/Delete, Save | SITE-ZONE ship hierarchy, Getwork Refresh (Estimate) |
| 20 | 203 | 3 | Dys SmartPick, GSD Point Between/Intersection, Robot Snap | Option 1 filters shared across all commands (Element/Aid/Pline/Ppoint/Screen/Graphic) |

## Key images (Korean\)
- ComUserImages: savescope01NLS, SaveExclusion01NLS, lock01NLS, dbrobotNLS, robot_snap-circular-On, robot_lockorientation01, robot_local_axis01
- EXP3DBasicsUserImages: robot.png, dbsave01NLS_s.png
- DysUserImages: smartpk03, smartpk61, pointintersect01 / GsdImages: intersect01
- CATRgwUserImages: CATRgw-gs-ReportGeneration

## Notes
- Steel Outfitting Design manual is not installed → Structure Design is used instead (Assumption)
- NC/cutting → DELMIA DelDst (Derived)
