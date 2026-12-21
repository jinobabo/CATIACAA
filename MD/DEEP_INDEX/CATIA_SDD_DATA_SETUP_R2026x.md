```text
Source File: Source/CATIA/Program/Korean/SddUserMap/{sfd-c-DataSetup, sfd-t-SetEnvForStructureApplication, sfd-t-StructureResources-Manipulate,
             sdd-t-Material-Apply, sfd-t-ad-Section-Create, sfd-m-ad-Section-sb, sfd-c-ad-Section-NameConvention}.htm
             + Source/CATIA/Program/Korean/PjrUserMap/{pjr-r-ResourceSets, pjr-t-PRM-SetupDataTableCreate, pjr-t-PRM-SetupDataTablePOProjectAssociate,
             pjr-t-PRM-SetupDataTableWorkWith, pjr-t-StructureCatalog-AddItems, pjr-c-Tables}.htm
Source Type: 3DEXPERIENCE R2026x Korean User Assistance (HTML, 본문 영문)
Scan Status: DEEP_INDEXED (Structure Design Data Setup 관련 페이지만)
Scan Date: 2026-12-04
Topics: Data Setup, Resource Table, Structure Resources, Common Geometry Resource, Structure Library Resources, Resources Catalog,
        Material-section table, Material-thickness table, Structure Section, Collaborative Space binding
Related: CATIA_MATERIAL_DEFINITION.md (Core Material 생성), CATIA_STRUCTURE_PROFILE_MEMBER.md, TOPIC/HWO_Profile_Section_Catalog_Handoff.md,
         CAA_SFD_GSD_R2026x.md (HWOStairGen SDD)
Cloud copy: 분석 후 삭제 (21장)
```

# Structure Design (SDD) Data Setup — 재스캔 방지 캐시

## 1. 환경 준비 순서 (Confirmed, sfd-t-SetEnvForStructureApplication)
1. Material import: Top bar **Add > Import > 3DXML** → 폴더 선택 → .3dxml 선택 → OK (또는 Material Definition으로 직접 생성 — CATIA_MATERIAL_DEFINITION.md)
2. Section import: 같은 방법(Add > Import > 3DXML). 또는 직접 생성 (Managing Sections)
3. **Data Setup** 앱에서 Common Geometry Resource / Structure Resources / Structure Library Resources에 resource 지정
4. 이 Resource Table을 **Collaborative Space(Project)에 연결**
5. **Share > Save > Save with Options**로 저장
6. Me > Preferences에서 Structure 옵션 설정
- 샘플 파일: "3DEXPERIENCE Desktop Apps Content Reference Guide: 구조 앱 콘텐츠" (위치는 미스캔)

## 2. Resource Table 작업 (Confirmed, pjr-t-PRM-*)
- 생성: Data Setup > **Resource Tables** 탭 → Resource Set ID 우클릭 > **Create a New Resource Table** → 이름 입력
  → 행의 **Unset** 셀 더블클릭(또는 우클릭 > Choose the assigned resource) → Search → resource 선택
- Space 연결: Resource Tables 탭에서 Table을 **Collaborative Project bindings** 노드에 drag & drop.
  같은 resource set을 가진 Table이 이미 그 Space에 연결돼 있으면 연결되지 않음. 해제는 우클릭 > Unbind the resource
- 편집: Table 우클릭 > Edit the selected Resource Table → 셀 우클릭 (Choose / Edit / Unset / Add a new resource sub item)
- 복사(Copy), Upgrade(아이콘 표시된 Table), Delete from Database 메뉴 있음. 복사본은 같은 resource를 가리킴

## 3. Resource Set 3종 (Confirmed, pjr-r-ResourceSets)
### 3.1 Common Geometry Resource (Space Referential / SFD / SDD)
| Logical Name | Type | 필수 |
|---|---|---|
| Common Geometry Reference | PLM Reference | Yes (기본 기준계) |
| Secondary Geometry References | PLM Reference | No |
| Common Reference Surface | PLM Reference (ReferenceSurfaceName) | Yes |
| SRS 2D Symbol Catalog / SRS ATS Catalog | Catalog | No |
| Project Dictionary | PLM KBA Component | Yes |
| Plane Properties / Mapping Rule | Business Rule (FactType) | No |

### 3.2 Structure Resources (SFD / SDD)
| Logical Name | Type | 필수 | 내용 |
|---|---|---|---|
| Molded Convention | XML | No | 없으면 CATIA 표준 orientation만 |
| 2D Symbol Catalog / Annotation Text Style Catalog | Catalog | No | 도면 |
| Rules Catalog | Catalog | No | color·naming·sync naming 등 Action Rule |
| Project Dictionary | PLM KBA Component | **Yes** | 없으면 Plate, Panel, Stiffener, Member, Opening, SFE 표준 class만 |
| Shell Expansion Drawing Template | XML | **Yes** | |
| Structure Fastener Catalog | Catalog | No | |
| **Resources Catalog** | Catalog | No | material-section, material-thickness, opening, slot, endcut table |
| Structure PLM Modeling Definition | XML | No | PLM type / customer extension |
| Structure Reference Catalog | Catalog | No | 파라메트릭 contour, endcut, opening, slot, chamfer reference |

### 3.3 Structure Library Resources
- Rules / Resources / Structure Reference / Structure Fastener **Library**(General Library). Catalog와 Library를 둘 다 지정하면 **Library 우선**

## 4. Resources Catalog 만들기 (Confirmed, pjr-t-StructureCatalog-AddItems)
- Add > Content > Catalog > **Catalog** → 우클릭 Insert > New Chapter
  (chapter는 catalog 바로 아래에 하나씩. **chapter 밑에 chapter를 두면 무시됨**)
- chapter 우클릭 Insert > Insert Existing Object → table/reference object 선택
- chapter 우클릭 Chapter > Manage Keywords → **ResourceIdentifier**(String) 추가:
| Catalog | Chapter | ResourceIdentifier |
|---|---|---|
| Resources Catalog | Material-thickness | StrRsc_MaterialThicknessTable |
| | Material-section | StrRsc_MaterialSectionTable |
| | Opening | StrRsc_OpeningTable |
| | Slot | StrRsc_SlotTable |
| | Endcut | StrRsc_EndcutTable |
| Structure Reference Catalog | Parametric contours | StrRsc_ParametricContourReference |
| | Endcuts | StrRsc_EndcutReference |
| | Openings | StrRsc_OpeningReference |
| | Slots | StrRsc_SlotReference |
| | Chamfers | StrRsc_ChamferReference |

## 5. Material Table 형식 (Confirmed, pjr-c-Tables)
- 열: **Material**(재질 등급) / **Object**(Section 이름 또는 두께) / **DS_Applicable**(Section인지 Thickness인지) / **Preference**(Yes = 권장). 모두 String
- 두께 = Panel/Plate 생성·수정 시 사용, Section = Stiffener/Member 생성·수정 시 사용
- **Material Table이 없으면**: Plate는 DB에서 재질을 고르고 두께는 직접 입력, Stiffener/Beam은 DB에서 재질·Section을 고름 → **필수 아님**
- Slot / Opening / Endcut Table: 이름·Type·Applicable·BitmapName(String) + 치수(mm). Opening 치수 옆 열 0=무시 / 1=잠금 / 2=편집 가능. Endcut DS_LinkToRef 0/1

## 6. Section reference (Confirmed, sfd-t-ad-Section-Create / Section-NameConvention)
- Add > Content > **Structure** > Structure Section (그 밖에 Structure Contour / Design Unit / Endcut / Opening / Slot / System)
- Properties의 **Section Standard**(예: AISC) 문자열은 material-section·endcut·slot table의 section standard 열과 같아야 함
- 하위 절차: Sketching Profiles, Anchor Points, Simplified Representation, Generic Section → Resolved Sections, Parametric Section
- Simplified representation의 선에는 key 번호를 붙임 (Feature Name `Line.x(3)` = MoldedFlange1). 사용 key: MoldedFlange1 / MoldedFlange2 / Outer / WebInner

## 7. 세션 로드 (Confirmed, sfd-t-StructureResources-Manipulate)
- Operation > **Structure Resources Manager**: Data Setup의 Structure Resources를 세션에 Load/Unload(속도용). Data Setup에 없는 resource를 수동 지정해 Load도 가능

## 8. Raw Material (Confirmed, sdd-t-Material-Apply)
- Plate / Parametric Plate / Member / SFE / Stiffener 대화상자의 Raw Material Toolbox. Raw material은 Specification Management에서 생성
- Operation > Structure Cut-list = raw material 반영 리포트(HTML)

## 9. HWOStairGen(CAA) 적용 메모 (Derived)
- CAA SetMaterial / SetSection은 이름으로 DB를 찾음 → **Data Setup Material Table은 필수가 아님**.
  필요한 것: ① DB에 Core Material(예 SS400) ② DB에 Structure Section(예 Angle L 75x75x6) ③ Project Dictionary가 있는 Structure Resources + Common Geometry Resource가 현재 Space에 연결
- hwo_stair_sections.csv의 CATIA 이름 = Section reference의 Title, Material의 Title과 정확히 같아야 함 (미확인: 검색 키가 Title인지 PLM_ExternalID인지)
