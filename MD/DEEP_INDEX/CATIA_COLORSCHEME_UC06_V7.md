---
Source File: Value Commitment\의장\Use Case\R&D Usecase list_V7_ER_ER No Mapping.xlsx (sheet "Use Case 명세서", UC-06, rows 56-131); Claude\의장\SIL\Req from HWO\의장\Color Scheme.pdf (p1-3); D:\Program\Korean (LreUserMap, ComUserMap)
Source Type: Excel spec + requirement PDF + CATIA R2026x manual
Source Version: UC list V7 (2026-10-01)
Scan Status: DEEP_INDEXED
Scan Date: 2026-10-01
Last Deep Scan Date: 2026-10-01
Topics: Accommodation, Color Scheme, Material, Camera, Room Class, Web viewer
Keywords: OUT-112, UC-06, ER180265, ER180266, Pick and Apply, Create Camera, Selection Trap, Duplicate Material
Output: OUTPUT\STORYBOARD_STEP\HWO_VC_D6.01_StoryBoard_Outfitting_OUT-112_Color Scheme_V5.pptx
---

# UC-06 (OUT-112) Color Scheme: V7 spec delta and Fit/Gap

## V6 → V7 change (Confirmed)
- V6 had a single 6-step Main Flow. V7 adds 5 scenarios:
  A. Room 지정 → 내장재 적용 → 도면 생성 (1 Room 선택/Class 지정, 2 내장재 적용 2.A/2.B, 3 Perspective View (camera), 4 도면 생성)
  B. Project 설정 (Room Class별 Room Application, Naming Rule-based expected class)
  C. 선주 조회 (원격 가상 업무 환경 → Color Scheme Web, only public materials, no save)
  D. 선주 계정 관리 (ID, PW, expiry date, Project)
  E. Material 관리 (search by category; add, delete, modify, copy; image, Maker, Name, owner-public flag)
- New precondition: Room modeling done, models categorized (Furniture, Curtain, Wall, Deck): reflect in the Accom. Catalogue.
- Trigger = "???" (undefined). The old V6 UC-06 block is still duplicated at rows 133-142.

## Fit/Gap (17 items)
OOTB: Room selection (Space Allocation / Selection Trap), Material apply (single/multiple/tree), Texture, Create Camera / Cameras panel
Partial: 2.A Pick and Apply + UI, model category (Estimate), Space drawing + report, Material CRUD (Create/Duplicate/Remove/Import), Web viewing (Estimate)
Gap: Room Class, Room Application, Naming Rule class, 2.B category UI, Room-type grouping / 1 PDF, Material attributes (Maker / owner-public), owner accounts, Web material swap

## Manual pages / images used
- LreUserMap/lre-t-CameraAngleChoose → LreUserImages/camera-selection-01NLS.png, db-Cameras02NLS.png
- LreUserMap/lre-t-Material-Create, -DuplicateApply, -Remove, lre-t-MatLibraryBriefcase → command icons (IconsNormal/I_Material_CreateMaterials, Icons22/CATRbaCopyMaterials, CATRbaImportMatCatalog, I_CXPPickMaterial)
- ComUserMap/exp3dbasics-t-PointerSelectionTrap → ComUserImages/SelectionTrap.gif
- Reused from V4: Space Reference / Space Drawing / Pick and Apply / Core-Covering / 3D Preview images
