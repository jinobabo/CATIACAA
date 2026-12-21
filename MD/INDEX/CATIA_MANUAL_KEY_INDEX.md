---
Source File: D:\Program\Korean (3DEXPERIENCE User Assistance, Korean locale)
Source Type: HTML Help (DSDoc) — TOC XML + per-app structure.xml
Source Version: R2026x GA (What's New 항목 기준, 일부 R2024x/R2025x 이력 포함)
Scan Status: KEY_INDEXED (CATIA only)
Scan Date: 2026-09-24
Last Deep Scan Date: -
Topics: CATIA, 3DEXPERIENCE, Outfitting, Piping, HVAC, Electrical, Structure, Drafting, Symbol, Knowledgeware, EKL
Keywords: DSDoc, TOC, structure.xml, UserMap, AdminMap, my_appid, contextscope
---

# CATIA Manual — Key Index (Light Indexing)

> 범위: `D:\Program\Korean` 중 **CATIA 브랜드 앱**만. DELMIA/ENOVIA/SIMULIA/BIOVIA/GEOVIA/Netvibes/SOLIDWORKS 전용 앱은 제외.
> 방법: 루트 TOC XML(`DSDoc*.xml`)과 앱별 `structure.xml`(목차)만 읽음. **본문 HTM은 읽지 않음** (Full Indexing 금지 정책 준수). 원본 수정/복사 없음.

## 1. 매뉴얼 전체 구조 (Confirmed)

```text
D:\Program\Korean\
├── DSDoc.xml                        ← Global Root TOC (xml:lang="ko")
│   ├─ IMPORT DSDoc_3DEXPERIENCE_TOC.xml     (플랫폼 공통: Desktop Apps, EKL, PLM Components, Preferences)
│   ├─ IMPORT DSDoc_3DModelingApps_TOC.xml   ★ CATIA 본체 (3D Modeling 쿼드런트)
│   │    └─ IMPORT 3DXSW / 3DDesignApps / 2DDesignApps (SOLIDWORKS) / BIOVIA / VirtualPlanet
│   ├─ IMPORT DSDoc_InformationIntelligenceApps_TOC.xml (Netvibes)
│   ├─ IMPORT DSDoc_ContentAndSimulationApps_TOC.xml    (DELMIA/SIMULIA)
│   ├─ IMPORT DSDoc_SocialAndCollaborativeApps_TOC.xml  (ENOVIA)
│   ├─ IMPORT DSDoc_Installation_Setup_TOC.xml          (+ Admin/Install TOC)
│   ├─ gloss_idx.xml (용어집)
│   └─ Custom_TOC.xml (CAA 파트너/고객 확장)
├── <Prefix>UserMap\   ← 앱별 User Guide 폴더 (예: PipUserMap)
│   ├── structure.xml   ← 해당 앱 목차 (Root name = 앱 이름)
│   ├── <prefix>-c-*.htm  Concept (개념/About)
│   ├── <prefix>-t-*.htm  Task (작업 절차)
│   ├── <prefix>-r-*.htm  Reference (UI/Action Bar/What's New `-r-wn`)
│   ├── <prefix>-m-*-sb.htm  Map/Section 표지 (챕터 헤더)
│   └── 공유 토픽 (예: fluidicinfra-*, CATDataInfoPanel-*, InfraSpreadsheet-*, wcg-* 가 PipUserMap에 포함)
├── <Prefix>AdminMap\  ← 관리자 가이드 (Pip/Rcw/Hva/Sdw Admin)
├── <Prefix>UserImages / UserIcons / UAPanelMap  ← 이미지, 아이콘, User Assistance Panel
└── *Tu*  (튜토리얼 폴더, 예: CATCcvTuMoldedPart*)
```

- 최상위 폴더 수: 약 3,000개+ (목록 API 2,000개 상한으로 잘림). 대부분이 앱별 Map/Images/Icons 폴더.
- `DITEM` 속성 의미: `dir`=폴더, `my_appid`=라이선스 앱 ID(예: CATPIPA_AP), `contextscope`=onpremise/cloud, `availability`=GA/LA/CA(Controlled).
- 도메인(쿼드런트) 이름 일부는 한국어(전기 및 전자 시스템, 유체 시스템, 시스템 아키텍처, 시스템 통합), **앱/토픽 제목은 대부분 영문**.

## 2. CATIA 도메인 요약 (Confirmed)

| Domain | 앱 수 | 목차 확보 | 목차 토픽 수 |
|---|---:|---:|---:|
| 3D Modeling (top) | 1 | 1 | 10 |
| 3DPlay | 3 | 1 | 17 |
| 3D Modeling Core | 18 | 18 | 4,548 |
| Digitized Shape | 5 | 4 | 487 |
| Electrical & Electronic Systems | 10 | 9 | 1,711 |
| Fluid Systems | 8 | 8 | 1,326 |
| Mechanical Systems | 21 | 20 | 4,131 |
| Multidiscipline Automated Engineering | 19 | 16 | 910 |
| Multidiscipline Engineering | 40 | 33 | 6,033 |
| Styling | 16 | 15 | 2,786 |
| Systems Architecture | 12 | 9 | 1,690 |
| Systems Integration | 7 | 7 | 1,213 |
| Systems Modeling and Execution | 5 | 5 | 888 |
| Platform Common (3DEXPERIENCE TOC) | 4 | 4 | 2,028 |
| 3D Design (SOLIDWORKS TOC, CATIA 공유) | 1 | 1 | 582 |
| Admin (Fluid Systems) | 3 | 3 | 426 |
| **합계** | **173** | **154** | **28,786** |

## 3. 앱 목록 (Domain → App → 폴더)

범례: ★ = HWO 의장(Outfitting)/선체/도면/라이브러리 관련 우선 앱(Derived), ✗ = structure.xml 없음(폴더 미설치 또는 목차 없음)

### 3D Modeling (top)

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| 3DSketch | `CATX3dsketUserMap` | X3DSKET_AP | cloud | 10 |  |

### 3DPlay

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| 3DPlay Web App | `X3dplawWidgetMap` | X3DPLAW_AP,X3DPLAN_AP | - | ✗ | (목차 없음) |
| 3DPlay for Desktop | `X3dplayUserMap` | X3DPLAY_AP | - | ✗ | (목차 없음) |
| 3DPlay for Windows Store | `X3dplayWin10Map` | X3DPLAO_AP | cloud | 17 | 3DPlay Basics; Supported PLM Objects and 2D and 3D File Formats; Starting 3DPlay for Desktop and Opening Content; Viewing Content; Displaying Simulation Cont… |

### 3D Modeling Core

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| Collaborative Design | `Cd1UserMap` | BIOBSC_AP,CATBSA_AP,CATLFSB_AP,DELAPF_AP,DELAPO_AP,DELASY_AP,DELAWG1_AP,DELAWG2_AP,DELECE_AP,DELEWD_AP,DELFIT_AP,DELHBR_AP,DELLMG1_AP,DELLMG_AP,DELMDF_AP,DELMHT_AP,DELMMG_AP,DELMSG_AP,DELNDR_AP,DELOLP_AP,DELPBF_AP,DELPSU_AP,DELROS_AP,DELRSF_AP,DELRST_AP,DELSIM_AP,DELSLA_AP,DELSMG_AP,DELSWG1_AP,DELSWG2_AP,DELTSA_AP,DELVOA_AP,DELWMG_AP,DELWSU_AP,DELWU1_AP | onpremise,cloud | 37 | Collaborative Design Basics; Accessing Collaborative Design; Sharing Data; Working with Asynchronous Mode; Synchronizing Mode; 3DSwym with Co-Review; Use Cas… |
| Functional Plastic Parts | `Fm1UserMap` | CATFM1_AP,CATFMP_AP | onpremise,cloud | 338 | Functional Plastic Parts Basics; Workflow; Organizing Functional Specifications; Creating Basic Features; Creating Functional Features; Creating Dress-up and… |
| Generative Shape Design Essentials | `Gs1UserMap` | CATGSD_AP,CATGS1_AP,CATABT_AP,CATGSO_AP,CATDL1_AP | onpremise,cloud | 378 | Generative Shape Design Essentials Basics; Working with Shortcut Toolbars; Creating Wireframe Geometry; Creating Surfaces; Creating Fillets; Performing Opera… |
| ★ Generative Shape Design | `GsdUserMap` | CATGSD_AP,CATGS1_AP,CATABT_AP,CATGSO_AP,CATDL1_AP | onpremise,cloud | 533 | Generative Shape Design Basics; Working with Shortcut Toolbars; Creating Wireframe Geometry; Creating Surfaces; Creating Fillets; Performing Operations on Sh… |
| Generative Shape Design Plus | `Gs3UserMap` | CATGSD_AP,CATGS1_AP,CATABT_AP,CATGSO_AP,CATDL1_AP,CATGS3_AP,CATKWM_AP | onpremise,cloud | 461 | Generative Shape Design Plus Basics; Working with Shortcut Toolbars; Creating Wireframe Geometry; Creating Surfaces; Creating Fillets; Performing Operations … |
| Geometry Idealization | `CatMuesUserMap` | CATMUES_AP | onpremise,cloud | 531 | Geometry Idealization Basics; Tutorials Index; Standard; Check and Repair; Defeature; Idealize; Wireframe; Surface; Solid; Transform; Composite; Display; Tar… |
| Geometry Idealization Essentials | `CatMueeUserMap` | CATMUEE_AP | onpremise,cloud | 398 | Geometry Idealization Essentials Basics; Tutorials Index; Standard; Check and Repair; Defeature; Idealize; Wireframe; Surface; Solid; Transform; Composite; D… |
| Human Design | `IhuUserMap` | CATIHU_AP | onpremise,cloud | 84 | Human Design Basics; Creating Humans; Importing a Human; Searching for a Human; Applying Predefined Visualization Settings; Changing Human Appearance; Displa… |
| Lattice Design | `CATLtdUserMap` | CATLTD_AP | onpremise,cloud | 71 | Lattice Design Basics; Designing Lattice Area; Working with Lattice Design Assistant; Generating Lattices; Administration |
| Mechanical Part Reconstruction | `CatAirUserMap` | CATAIR_AP | LA | 15 | Mechanical Part Reconstruction Basics; Working with the Reconstruction Assistant; Disabling Features of a Part |
| Natural Shape | `LseUserMap` | CATLSP_AP | onpremise,cloud | 116 | Natural Shape Basics; Drawing Geometry; Modifying Shapes; Connecting Shapes; Transforming Geometry; Experiencing 3D Motion Study of Mechanisms; Applying Indu… |
| ★ Part Design | `PdgUserMap` | CATPD1_AP,CATPDG_AP,CATPD3_AP | onpremise,cloud | 523 | Part Design Basics; Tutorial: Creating a Parametric Casting Mounting Part; Workflow; Working with Shortcut Toolbars; Creating Positioned Sketches; Sketch-Bas… |
| Part Feature Recognition | `Fr1UserMap` | CATFR1_AP | onpremise,cloud | 47 | Part Feature Recognition Basics; Workflow; Making the Most of the App; Recognizing Features Manually; Recognizing Features Automatically; Working with Fillet… |
| Shape Healing | `Ha1UserMap` | CATHA1_AP | onpremise,cloud | 132 | Shape Healing Basics; Working with Modules; Analyzing Models; Preparing Models; Creating Geometry; Assembling Surfaces; Using Generic Tools; Reference Inform… |
| Sketcher | `DysUserMap` | CATPD1_AP,CATPDGWN_AP | onpremise,cloud | 248 | Sketcher Basics; Workflow; Using Sketcher Tools; Sketching Simple Profiles; Sketching Pre-Defined Profiles; Performing Operations on Profiles; Editing Sketch… |
| Virtual to Real Shape Morphing | `RsoUserMap` | CATRSO_AP | onpremise,cloud | 68 | Virtual to Real Shape Morphing Basics; Introductory Concepts; Using Digitized Morphing; Managing Wireframe; Reference Information |
| x3D Design | `CATCxdUserMap` | CATXDES_AP | cloud | 494 | x3D Design Basics; Working with 3DSpace and Other Apps; Standard Area; Sketch Section; Wireframe Section; Features Section; Surfaces Section; Transform Secti… |
| xDirect Design | `CATXnsUserMap` | CATXNS_AP | cloud | 74 | xDirect Design Basics; Standard; Direct Edit; Tools; Lifecycle; View; Marketplace Section; Working with 3DSpace; Reference Information: Design Range Management |

### Digitized Shape

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| 3D Printing Preparation | `StlUserMap` | CATTLS_AP,CATTLE_AP | onpremise,cloud | 60 | 3D Printing Basics; Displaying Clouds of Points or Meshes; Displaying Information; Activating a Portion of a Cloud of Points; Importing and Exporting; Perfor… |
| Digitized Shape Preparation | `DseUserMap` | CATDSE_AP | onpremise,cloud | 173 | Digitized Shape Preparation Basics; Introductory Concepts; Displaying Clouds of Points or Meshes; Activating a Portion of a Cloud of Points; Extracting Data … |
| Digitized Shape Sculpting | `DssDeprecatedUserMap` | noappid | - | 0 | (목차 없음) |
| Digitized Shape to Surface | `QsrUserMap` | CATQSR_AP | onpremise,cloud | 196 | Digitized Shape to Surface Basics; Introductory Concepts; Displaying Clouds of Points or Meshes; Modifying Cell Properties; Activating a Portion of a Cloud o… |
| Experience Models Preparation | `DisUserMap` | CATDIS_AP | onpremise,cloud | 58 | Experience Models Preparation Basics; Tutorial: Simplifying and Optimizing a Car Model; Setting Up the Preparation Process; Running the Preparation in Intera… |

### Electrical & Electronic Systems

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| Circuit Board Design | `CbdUserMap` | CATCBD_AP | onpremise,cloud | 63 | Action Bar; Circuit Board Design Basics; Getting Started; Creating Electronic Objects; Creating Layout Features; Creating Rigid Flex Features; Navigating the… |
| ★ Electrical 3D Design | `EhdAssemblyUserMap` | CATEHIA_AP,CATGED_AP | onpremise,cloud | 386 | Electrical 3D Design Basics; Tutorial: Using Network Assistant; Creating Electrical Objects; Migrating Connection Points; Revealing Warnings; Inserting Elect… |
| ★ Electrical 3D Part Design | `EhdPartUserMap` | CATEHIB_AP | onpremise,cloud | 244 | Electrical 3D Part Design Basics; Tutorial: Creating Flat Cables; Creating Branches; Routing Branches; Using Immersive Branch Definition; Working with Protec… |
| Electrical Manufacturing Preparation | `EhfUserMap` | CATEHF_AP | onpremise,cloud | 207 | Electrical Manufacturing Preparation Basics; Procedure for Electrical Manufacturing Preparation; Documentation Generation Process; Formboard Generation Proce… |
| ★ Electrical Raceway 3D Design | `RcwUserMap` | CATRCWA_AP | onpremise,cloud | 130 | Electrical Raceway 3D Design Basics; Table Browser; Data Information Panel; Managing Fluidic Resources Cache; Defining a Context from an Object; Creating a R… |
| ★ Electrical Raceway 3D Part Design | `RcwPartUserMap` | CATRCWB_AP | onpremise,cloud | 98 | Electrical Raceway 3D Part Design Basics; Data Information Panel; Node Table Panel; Table Browser; Creating a Rigid Route by Importing Nodes; Editing Routes;… |
| ★ Electrical Systems Design | `EleUserMap` | CATELE_AP,CATELP2_AP | onpremise,cloud | 462 | Electrical Systems Design Basics; App Concepts; Data Information Panel; Connecting Electrical Components Tutorial; Managing Objects in the Tree; Modifying In… |
| Flexible Circuit Board Design | `FcbUserMap` | CATFBD_AP | onpremise,cloud | 38 | Flexible Circuit Board Design Basics; Creating a Flexible Board; Creating Constraints Areas; Creating Holes and Cutouts; Drilling Holes; Working with Compone… |
| ★ Hanger Design | `HgrUserMap` | CATHGR_AP | onpremise,cloud | 83 | Hanger Design Basics; Setting up the Environment; Introductory Concepts; Defining Hanger Objects; Instantiating Hanger Objects; Validating Following Support … |
| Rigid Flexible Circuit Board Design | `RbdUserMap` | CATRBD_AP | onpremise,cloud | ✗ | (목차 없음) |

### Fluid Systems

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| ★ Engineering Specification Capture & Reuse | `EseUserMap` | CATESE_AP | onpremise,cloud | 108 | Engineering Specification Capture &amp; Reuse Basics; Working with Technological Tables; Working with Part Filters; Analyzing Technological Tables and Part F… |
| ★ Generative Fluid 3D Design | `SdpUserMap` | CATSDP_AP | onpremise,cloud | 107 | Generative Fluid 3D Design Basics; Inserting Automatic Parts; Advanced Spool Capability; Replacing a Part by a Fluidic Part Inside a Specification; Working w… |
| ★ HVAC 3D Design | `HvaUserMap` | CATHVAA_AP | onpremise,cloud | 144 | HVAC 3D Design Basics; Table Browser; Data Information Panel; Managing Fluidic Resources Cache; Defining a Context from an Object; Placing Equipment; Working… |
| ★ HVAC 3D Part Design | `HvaPartUserMap` | CATHVAB_AP | onpremise,cloud | 120 | HVAC 3D Part Design Basics; Data Information Panel; Node Table Panel; Route Information Panel; Table Browser; Editing Routes; Isolating Route Nodes; Generati… |
| ★ HVAC Systems Design | `HleUserMap` | CATHLE_AP | onpremise,cloud | 274 | HVAC Systems Design Basics; App Concepts; Data Information Panel; Managing Objects in the Tree; Working with Diagram Views; Working with Frames and Titlebloc… |
| ★ Piping & Tubing 3D Design | `PipUserMap` | CATPIPA_AP | onpremise,cloud | 155 | Piping &amp; Tubing 3D Design Basics; Table Browser; Data Information Panel; Managing Fluidic Resources Cache; Defining a Context from an Object; Placing Equ… |
| ★ Piping & Tubing 3D Part Design | `PipPartUserMap` | CATPIPB_AP | onpremise,cloud | 120 | Piping &amp; Tubing 3D Part Design Basics; Data Information Panel; Node Table Panel; Route Information Panel; Table Browser; Editing Routes; Isolating Route … |
| ★ Piping & Tubing Systems Design | `PleUserMap` | CATPLE_AP | onpremise,cloud | 298 | Piping &amp; Tubing Systems Design Basics; App Concepts; Data Information Panel; Managing Objects in the Tree; Working with Diagram Views; Working with Pipin… |

### Mechanical Systems

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| ★ 2D Layout for 3D Design | `Lo1UserMap` | CATLO1_AP | onpremise,cloud | 592 | 2D Layout for 3D Design Basics; Workflow; Inserting an Object; Managing Layout Representation; Managing Layout Sheets; Creating and Managing Views; Creating … |
| 2D Layout Insight | `Lo0UserMap` | CATLO0_AP | onpremise,cloud | 58 | 2D Layout Insight Basics; Managing Layout Representation; Managing Layout Sheets; Displaying Views; Browsing and Editing Templates: Template Browser; Browsin… |
| 3D Annotation Experience | `Lf0UserMap` | CATLF0_AP | onpremise,cloud | 22 | 3D Annotation Experience Basics; Annotation Display; Browsing Attributes: Attribute Browser; Captures |
| 3D Annotation Insight | `LftUserMap` | CATLFT_AP | onpremise,cloud | 35 | 3D Annotation Insight Basics; Exploring an Authoring Data in 3D Annotation Insight; Browsing Attributes: Attribute Browser; About Visualization Modes; Annota… |
| 3D Annotation Insight Web App | `A3iUserMap` | CATA3I_AP,ENO3DSE_AP | onpremise,cloud | 92 | 3D Annotation Insight Web App Basics; About the Home Page; About Linked Widgets; About Advanced Dynamic Loading in 3D Web Apps; About Visualization Modes; Re… |
| 3D Compose | `Catc3dUserMap` | CATC3D_AP | onpremise,cloud | 90 | 3D Compose Basics; About the Home Page; About Linked Widgets; About Visualization Modes; About Examine Selection and Edit Structure; Moving and Positioning O… |
| 3D Geometry Insight | `LdaUserMap` | CATLDA_AP | onpremise,cloud | 110 | 3D Geometry Insight Basics; Entering 3D Geometry Insight; Creating Support Geometries; Browsing Attributes: Attribute Browser; Working with Reviews; Working … |
| ★ 3D Tolerancing & Annotation | `FtaUserMap` | CATFTA_AP | onpremise,cloud | 399 | Working with 3D Tolerancing & Annotation workbenches; 3D Tolerancing &amp; Annotation Basics; Workflows; Annotations in Representation and Assembly Context; … |
| ★ Assembly Design | `AsdUserMap` | CATASD_AP | onpremise,cloud | 259 | Assembly Design Basics; Tutorial: Creating Instances of Inserts in a Milling Cutter; Working with the Product Flexibility; Adding Components; Analyzing the M… |
| Core & Cavity Separation | `CcvUserMap` | CATCCV_AP | onpremise,cloud | 227 | Core &amp; Cavity Separation Basics; Introductory Concepts; Tutorial: Creating a Molded Part; Using the Player; Editing Face Color; Smoothing Edges; Analyzin… |
| Die Face Design | `TdfUserMap` | CATTDF_AP | onpremise,cloud | 256 | Terms of Use; Die Face Design Basics; Introductory Concepts; Analyzing and Preparing the Part; Using Method Planning; Using Die Face; Creating Geometry; Perf… |
| ★ Drafting | `GdrUserMap` | CATGDR_AP | onpremise,cloud | 654 | Drafting Basics; Workflow; Managing Drawing Representation; Copying and Pasting Elements; Inserting an Object; Working with Sheets; Creating Views; Customizi… |
| ★ Drafting Template Essentials | `CATDteUserMap` | CATDTE_AP | onpremise,cloud | 41 | Drafting Template Essentials Basics; Working with Standards; Adding Attribute Links; About Querying Annotation Links; Refresh Texts; Woking with Label Templa… |
| Mechanical Systems Design | `KimUserMap` | CATKIM_AP | onpremise,cloud | 251 | Mechanical Systems Design Basics; Getting Started; Managing Engineering Connections; Defining the Mechanical Design; Creating Mechanism Representations; Defi… |
| Mechanical Systems Experience | `KinUserMap` | CATKIN_AP | onpremise,cloud | 135 | Mechanical Systems Experience Basics; Creating and Working with Simulations; Defining the Simulation Specifications; Running Simulations; Viewing the Simulat… |
| Mechanical Systems Kinematic Design | `CATKilUserMap` | CATKIL_AP | onpremise,cloud | 196 | Mechanical Systems Kinematics Design Basics; Getting Started; Engineering Connections; Defining the Mechanical Design; Creating Mechanism Representations; De… |
| Motion Design | `CATMdeUserMap` | CATMDE_AP | onpremise,cloud | 254 | Motion Design Basics; Introductory Concepts; Tutorials; Creating Mechanisms; Creating Mechanism Elements; Creating Machine Elements; Updating Mechanisms; Ani… |
| Mold Tooling Design | `MtdUserMap` | CATMTD_AP | onpremise,cloud | 180 | Mold Tooling Design Basics; Introductory Concepts; Working with Mold Tooling Design; Working with Mechanical Interfaces; Working with Functional Surfaces; Cr… |
| Natural Assembly | `LcpUserMap` | CATLCP_AP | onpremise,cloud | 77 | Natural Assembly Basics; Tutorials; Composing a New Design from Existing Products; Working with 3D Parts and Products; Managing Graphic Properties in Product… |
| Smart Mechanical Components | `Tg1UserMap` | CATTG1_AP | onpremise,cloud | ✗ | (목차 없음) |
| xDrawing | `CATXtaUserMap` | CATXTA_AP | cloud | 203 | xDrawing Basics; Working with 3DSpace and Other Apps; Workflows; Home Page; Standard Area; Working with MBD Views; Working with Annotations; Working with Dra… |

### Multidiscipline Automated Engineering

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| 3D Templates Capture | `D3DTempCaptUserMap` | CAT3TPC_AP | onpremise,cloud | ✗ | (목차 없음) |
| ★ Component Family Definition | `Kt1UserMap` | CATCFAM_AP | onpremise,cloud | 61 | Component Family Basics; Tutorial; Managing Options; Managing Families; Instantiating Families Items; About Data Setup for Component Family Definition; Using… |
| Design Optimization | `PeoUserMap` | CATPEO_AP | onpremise,cloud | 39 | Design Optimization Basics; Using the Optimization Function; Using the Constraint Satisfaction Function; Using the Design of Experiments Tool; Interpreting R… |
| ★ Drafting Template Design | `SdwAdminMap` | CATSDWA_AP | onpremise,cloud GA | 109 | Drafting Template Design Basics; Working with Sheet Templates; Working with Dress-up Templates; Working with View Templates; Working with View Update Rule Te… |
| Engineering IP Control | `Df1UserMap` | CATDF1_AP | onpremise,cloud | 33 | Engineering IP Control Basics; Introductory Concepts; Filtering a Product; Filtering and Merging a Product; Simplifying and Merging a Product; Removing IP fr… |
| ★ Engineering Rules Capture | `KwaUserMap` | CATKWA_AP | onpremise,cloud | 92 | Engineering Rules Capture Basics; Working With Parameters; About Working with Reference and Specification Documents; IP Protection; About Parametric Record; … |
| ★ Engineering Templates | `MultiDisTempCaptUserMap` | CATPKT_AP,CATKT1_AP | onpremise,cloud | 38 | Engineering Templates Basics; Creating an Engineering Template; Saving an Engineering Template in a Catalog; Using Engineering Templates; Customizing Prefere… |
| Know-how Apps Creation Suite / Get Started | `BktTutorialUserMap` | noappid | - | 6 | Introduction to Know-How Apps; Know-how Apps Access to Content; Creating an App Using the Know-how Apps Authoring Suite; About Search; Procedure for Creating… |
| Know-how Apps Creation Suite / Know-how Apps Creation | `ApfUserMap` | CATKACR_AP | onpremise,cloud | 35 | Know-how Apps Creation Basics; Creating Entities Participating to Packages; Creating Relations Between Entities; Importing Files into a Resource Container; P… |
| Know-how Apps Creation Suite / Know-how Apps Resources | `AreUserMap` | CATKARE_AP | onpremise,cloud | 13 | Know-how Apps Resources Basics; Creating the Structure for Resources Folders; Creating a Folder; Importing a Directory; Importing Files; Exporting an Item to… |
| Know-how Apps Creation Suite / Know-how Apps User Experience | `UidUserMap` | CATKAUI_AP | onpremise,cloud | 32 | Know-how Apps User Experience Basics; Creating a Knowledgeware Dialog Box; Associating Actions to a Knowledge Dialog Box; Searching for Dialog Components; As… |
| Know-how Apps Creation Suite / Know-how Apps Components | `BktUserMap` | CATKACM_AP | onpremise,cloud | 148 | Know-how Apps Components Basics; Creating Types; Working With Operations; Generating the Process; Creating an App; Testing and Replaying the Process; Packagi… |
| Know-how Apps Creation Suite / Know-how Apps Logic | `KmlUserMap` | CATKALO_AP | onpremise,cloud | 37 | Know-how Apps Logic Basics; Creating a Library; About the Know-how Apps Logic Engine; Publishing a Concept; Customizing Concepts Display; Referencing Resources |
| ★ Knowledge Basics | `KwBasicsUserMap` | CATKWA_AP | onpremise,cloud | 95 | Knowledge Basics; Knowledge Features and Symbolic Interfaces in Modules; Creating and Working with Parameters; Working with Object Parameters; Managing Relat… |
| Mechanical Interface Templates Capture | `MitUserMap` | CATMITC_AP | onpremise,cloud | 31 | Mechanical Interface Templates Capture Basics; Workflow; Working with a Mechanical Interface Representation; Creating a Mechanical Interface Template; Workin… |
| ★ Quality Rules Capture | `KnowHowUserMap` | CATKWE_AP | onpremise,cloud | 64 | Quality Rules Capture Basics; Tutorial: Creating and Using a Reusable Function; Working with Rule Sets, Checks and Rules; Working with Quality Rules Configur… |
| ★ Quality Rules Reuse | `KweUserMap` | CATKE1_AP | onpremise,cloud | 77 | Quality Rules Reuse Basics; Selecting the Working Modes; Managing Rule Bases; Managing Rule Sets; Working with Expert Checks; Working with Expert Rules; Work… |
| Visual Scripting | `CATGgrUserMap` | CATGGR_AP | onpremise,cloud | ✗ | (목차 없음) |
| xGenerative Design | `XgdUserMap` | CATXGD_AP | cloud | ✗ | (목차 없음) |

### Multidiscipline Engineering

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| 3D Construction Management | `CAT3dcmUserMap` | CAT3DCM_AP | cloud LA | ✗ | (목차 없음) |
| ★ Accommodation Design | `AgtUserMap` | CATAGT_AP | onpremise,cloud | 51 | Accommodation Design Basics; Working with Walls; Creating a Compartment; Working with Ceilings; Working with Coverings; Creating Sills; Creating a Connector;… |
| Bent Part Design | `SmbUserMap` | CATSMB_AP | onpremise,cloud | 57 | Bent Part Design Basics; Drawing; Creating 3D Shapes; Modifying 3D Shapes; Mirroring Geometry; Adding 3D Constraints and Equations; Checking Overlapping; Imp… |
| Building & Civil Structures Engineering | `CATBcsUserMap` | CATBCS_AP | onpremise,cloud GA | ✗ | (목차 없음) |
| Building 3D Design | `Be3dUserMap` | CATBE3D_AP | onpremise,cloud | 232 | Building 3D Design Basics; Prepare Section; Design Section; Develop Section; Volume section; Diagnosing Computation Incidents; Defining Object Types; Compone… |
| Building and Civil Assemblies | `CegUserMap` | CATCEG_AP | onpremise,cloud | 176 | Building and Civil Assemblies Basics; Tutorials; Setting Up a Building and Civil Assemblies Session; Using B.I. Essentials; Defining Object Types; Creating C… |
| Building and Civil Structures Design | `BespUserMap` | CATBESP_AP | onpremise,cloud | 410 | Building and Civil Structures Design Basics; About Saving; Start a Building Project; Create a Sketch; Navigating and Viewing a Project; Managing Reference Do… |
| Buildings Space Planning | `LbdUserMap` | CATLBD_AP | onpremise,cloud | 251 | Buildings Space Planning Basics; About Saving; Create a Building Project; Navigating and Viewing the Building Project; Adding Stories; Updating the Building … |
| Buildings Structure | `BespDeprecatedUserMap` | noappid | - | 0 | (목차 없음) |
| Civil Engineering 3D Design | `Ce3dUserMap` | CATCE3D_AP | onpremise,cloud | 320 | Civil Engineering 3D Design Basics; Tutorial: Using Geolocation and B.I. Essentials; Handling Geolocation; Product Attributes, Construction Classification St… |
| Composites Braiding | `CpbUserMap` | CATCPB_AP | onpremise,cloud | 120 | Composites Braiding Basics; Introductory Concepts; Defining the Composites Parameters; Import, Export, and Manage External Data; Preparing for Import/Export … |
| Composites Design | `CpeUserMap` | CATCPE_AP,CATCPM_AP | onpremise,cloud | 381 | Composites Design Basics; Introductory Concepts; Tutorial - Grid Approach; Import, Export, and Manage External Data; Preparing for Import/Export of Files; De… |
| Composites Forming | `CcfUserMap` | CATCCF_AP | onpremise,cloud GA | 111 | Composites Forming Basics; Introductory Concepts; Designing Plies; Reviewing the Design; Generating Producibility and Simulations; Creating Geometry; Referen… |
| Composites Insight | `CpiUserMap` | CATCPI_AP | onpremise,cloud | 32 | Composites Insight Basics; Introductory Concepts; Reviewing the Composites Design; Reference Information |
| Composites Laser Projection | `CljUserMap` | CATCLJ_AP | onpremise,cloud | 24 | Composites Laser Projection Basics; Introductory Concepts; Creating a Laser Projector; Managing Laser Projection Files; Reference Information |
| ★ Concept Structure Engineering | `CatcseUserMap` | CATCSE_AP | onpremise,cloud GA | 309 | Concept Structure Engineering Basics; Tutorials; Workflow; Working with Modules; Creating and Modifying Geometry; Creating and Assigning FE Properties; Worki… |
| Concrete Structures 3D Design | `RebDeprecatedUsreMap` | noappid | onpremise,cloud | ✗ | (목차 없음) |
| Construction 3D Design | `CATCs3dUserMap` | CATCS3D_AP | cloud | 157 | Construction 3D Design Basics; Introductory Concepts; Preparing the Model; Designing Building Features; Creating Volume Features; Developing the Model; Desig… |
| ★ Fastening | `FsrUserMap` | CATFSM_AP | onpremise,cloud | 325 | Fastening Basics; Creating Fastener References; Creating Flexible Fasteners; Creating and Modifying Bundles; Instantiating Fasteners; Fasteners Specification… |
| Flow Driven Generative Design | `CatGdfUserMap` | CATGDF_AP | onpremise,cloud GA | 102 | Flow Driven Generative Design Basics; Workflow; Creating Fluid Sets; Flow Optimization; Flow Analysis; Parametric Optimization From a Flow Analysis; Parametr… |
| Functional Generative Design | `GdeUserMap` | CATGDE_AP | onpremise,cloud | 281 | Terms of Use; Functional Generative Design Basics; Workflow; About Design Explorations; About Design Envelopes; About Concept Shapes; Physics Manager; Diagno… |
| Functional Shape Design | `FseUserMap` | CATFSE_AP | onpremise,cloud | 84 | Functional Shape Design Basics; About the Functional Shape Design App; Inserting Shape Functional Sets; Creating Functions; Creating Wireframe Elements; Edit… |
| ★ Hull Form Modeling | `CatHfmUserMap` | CATHFM_AP | onpremise,cloud GA | 196 | Hull Form Modeling Basics; Working with Wireframes; Working with Surfaces; Modifying Shapes; Analyzing Shapes; Declaring Weight on a Product; Performing Hydr… |
| ★ Insulation Design | `InsUserMap` | CATINS_AP | onpremise,cloud | 82 | Insulation Design Basics; About the Layer Model for Insulation Design; Creating Insulation; Applying a Material; Migrating Deprecated Insulations; Creating C… |
| Layered Product Design | `CatLayUserMap` | CATLAY_AP | onpremise,cloud GA | 174 | Layered Product Design Basics; Introductory Concepts; Specifying the Model; Creating Transformations; Creating the Design; Reviewing; Working with Collaborat… |
| ★ Multi-Discipline Drafting | `SdwUserMap` | CATSDW_AP | onpremise,cloud GA | 209 | Multi-Discipline Drafting Basics; Working with Properties Tool; Working with Sheets; Working with Views; Working with View Rules; Loading a 3D Object; Workin… |
| ★ Space Referential | `SrsUserMap` | CATSRS_AP | onpremise,cloud | 76 | Space Referential Basics; Setting up the Environment; Creating Reference Plane System; Upgrading Reference Plane System; Modifying the Bounding Box; Modifyin… |
| ★ Space Allocation | `SplUserMap` | CATSPL_AP | onpremise,cloud | 89 | Space Allocation Basics; Setting up the Environment; Procedure for Creating Space References; Working with Space Structures; Creating Space Cells; Publishing… |
| ★ Sheet Metal Design | `SmdUserMap` | CATSMD_AP | onpremise,cloud | 199 | Sheet Metal Design Basics; Workflow; Managing the Default Parameters; Recognizing Features from an Existing 3D Shape; Creating Walls; Extruding; Creating Swe… |
| Sheet Metal for Hydro-formed Parts | `AslUserMap` | CATASL_AP | onpremise,cloud | ✗ | (목차 없음) |
| ★ Steel Outfitting Design | `SofUserMap` | CATSOF_AP | onpremise,cloud | ✗ | (목차 없음) |
| ★ Steel Connection Design | `CATScdUserMap` | CATSCD_AP | onpremise,cloud | 56 | Steel Connection Design Basics; Workflow; Creating Members; Creating Connection Plate Components; Creating Connection Hole Components; Creating a Connection … |
| ★ Stiffened Structure Concept | `CATSscpUserMap` | CATSSCP_AP | onpremise,cloud GA | 283 | Stiffened Structure Concept Basics; Tutorial: Creating Modular Design; Working with 3D Shapes; Managing Material Parameters and Materials; Managing Material … |
| Structural Generative Design | `SgdUserMap` | CATSGD_AP | onpremise,cloud | 389 | Terms of Use; Structural Generative Design Basics; Workflow; About Design Explorations; About Design Envelopes; About Design Optimization Methods; About Conc… |
| ★ Structural Package Design | `CrtUserMap` | CATCRT_AP | onpremise,cloud | 104 | Structural Package Design Basics; Defining Parameters; Creating the Package; Folding and Unfolding Carton Shapes; Refining the Package; Transforming the Pack… |
| ★ Structure Design | `SddUserMap` | CATSDD_AP | onpremise,cloud | 263 | Structure Design Basics; About Structure Design; Setting up the Environment; Using Common Geometry Reference; Working with Visu Assistant; Using Structure Re… |
| ★ Structure Functional Design | `SfdUserMap` | CATSFD_AP | onpremise,cloud | 274 | Structure Functional Design Basics; Setting up the Environment; Workflow; Working with Structure Systems; Creating Plane Systems and Grids; Working with Visu… |
| Terrain Preparation | `TrnUserMap` | CATTRN_AP | onpremise,cloud | 148 | Terrain Preparation Basics; Tutorials; Terrain Preparation Concepts; Handling Geolocation; Measuring a Point with Respect to a Reference; Working with Dynami… |
| ★ Weight Analysis | `WcgUserMap` | CATWCG_AP | onpremise,cloud | ✗ | (목차 없음) |
| ★ Weld Design | `WdgUserMap` | CATWDG_AP | onpremise,cloud | 68 | Weld Design Basics; Getting Started; Creating a Bundle of Welds; Creating a Weld Body; Creating Welds; Derived Representations; Working with Drafting; Genera… |

### Styling

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| 3D Rendering Preparation | `CATVipUserMap` | CATVIP_AP | onpremise,cloud | 31 | 3D Rendering Preparation Basics; Essentials Section; Refine Section |
| Appearance Definition | `CATAprUserMap` | CATAPR_AP | onpremise,cloud | ✗ | (목차 없음) |
| Creative Design Experience | `CATSpkUserMap` | CATSPK_AP | onpremise,cloud | 196 | Creative Design Experience Basics; Selecting Objects; View Manipulation; Creating Elements; Creating Surfaces from Curves; Creating Surface Primitives; Creat… |
| FreeStyle Shape Design | `FssUserMap` | CATFS1_AP,CATFSS_AP | onpremise,cloud | 314 | FreeStyle Shape Design Basics; Working with Modules; Creating Shapes; Modifying Shapes; Operating on Shapes; Analyzing Shapes; Viewing Shapes; Managing Views… |
| ICEM Design Experience | `IdxUserMap` | CATIDX_AP | onpremise,cloud | 339 | ICEM Design Experience Basics; Working with General Commands; Creating Shapes; Modifying Shapes; Analyzing Shapes; Using Tools; Reference Information |
| ICEM Shape Design | `IcmUserMap` | CATICM_AP,CATIEX_AP | onpremise,cloud | 349 | ICEM Shape Design Basics; Working with Modules; Creating Curves and Construction Geometry; Creating Surfaces; Analyzing Shapes; Modifying Shapes; Viewing Sha… |
| Imagine & Shape | `ImaUserMap` | CATIMA_AP | onpremise,cloud | 199 | Imagine and Shape Basics; Basic Concepts; Tutorial; Sketching a Curve; Creating Primitives; Drawing a Mesh; Creating Stripped Surfaces; Creating Tubular Surf… |
| Live Rendering | `LreUserMap` | CATLRE_AP | onpremise,cloud | 178 | Live Rendering Basics; Managing Materials; Modifying Materials Appearances; Importing Props; Managing Ambiences; Rendering; Light Sources; Cameras; Decals; A… |
| Mechanical Surface Refinement | `SrfUserMap` | CATSRF_AP | onpremise,cloud | 141 | Mechanical Surface Refinement Basics; Working with Modules; Features; Advanced Analysis; Using Tools; Manually Updating a 3D Shape; Reference Information |
| Natural Sketch | `NtsUserMap` | CATNTS_AP | onpremise,cloud | 70 | Natural Sketch Basics; Managing Layers; Managing Planes and Viewpoints; Sketching; Tracing; Modifying the Color of Curves; Managing the Opacity and the Thick… |
| Product Perception Experience | `PpxUserMap` | CATPPX_AP | onpremise,cloud | 148 | Workflows; Tutorial: Getting Started with Variants; Product Perception Experience Basics; Inserting a Product in the Experience; Checking for New Data; Manag… |
| Rendering Scene Design | `RtrUserMap` | CATRTR_AP | onpremise,cloud | 153 | Rendering Scene Design Basics; Managing Materials; Modifying Materials Appearances; Creating a Rendering Scene; Managing Ambiences; Light Sources; Cameras; D… |
| Sketch Tracer | `FskUserMap` | CATFSK_AP | onpremise,cloud | 31 | Sketch Tracer Basics; Importing Images as a Support; Deleting Images; Transforming Images; Working on Images; Setting Up a Perspective; Managing Views; Using… |
| Validation Rendering | `CATLrxUserMap` | CATLRX_AP | onpremise,cloud | 163 | Validation Rendering Basics; Managing Your Scene; Editing Object Properties; Managing Materials; Modifying Materials Appearances; Importing Props; Rendering;… |
| XR Manager | `CATXrmUserMap` | CATXRM_AP | LA | 16 | Basic Concepts; Workflow; XR Manager Basics; Loading and Positioning a Visualization Model; Defining the Tracking Model; Defining the Initialization Viewpoin… |
| xShape Design | `CatXsdUserMap` | CATXSD_AP | cloud | 458 | xShape Design Basics; Working with 3DSpace and Other Apps; Standard Area; Sketch Section; Subdivision; Features; Assembly; Tools Section; Lifecycle Section; … |

### Systems Architecture

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| Electrical & Electronics Architecture | `EewUserMap` | CATEEW_AP,CATEEWC_AP | onpremise,cloud | ✗ | (목차 없음) |
| Failure Modes Effects Analysis | `FmeUserMap` | CATFME_AP | onpremise,cloud GA | 281 | Failure Modes Effects Analysis Basics; Workflow for Setting up the Environment for Public API to Customize Analyses; Introductory Concepts; Managing Structur… |
| Fault Tree Analysis | `FttUserMap` | CATFTT_AP | onpremise GA | 60 | Fault Tree Analysis Basics; Managing a System Architecture; Defining a Fault Tree; Managing Formulas and Reliability Sources; Computing a Fault Tree; Importi… |
| Functional & Logical Design | `FleUserMap` | CATFLE_AP | onpremise,cloud | 457 | Functional &amp; Logical Design Basics; Managing RFLP Systems; Defining Functions and Logical Components; Connecting Functions and Logical Components; Defini… |
| Preliminary Risk Assessment | `PraUserMap` | CATPRA_AP | onpremise,cloud GA | 233 | Preliminary Risk Assessment Basics; Workflow for Setting up the Environment for Public API to Customize Analyses; Introductory Concepts; Managing Structures;… |
| Product Structure Design | `VpeUserMap` | CATVPE_AP | onpremise,cloud | ✗ | (목차 없음) |
| ★ Symbol Design | `SymbUserMap` | CATSYMB_AP | onpremise,cloud | 38 | Symbol Design Basics; Managing a Symbol with Symbol Design; Working with 2D Geometry; Working with Drafting Commands |
| Systems 3D Allocation | `LfsUserMap` | CATLFS_AP | onpremise,cloud CA | ✗ | (목차 없음) |
| ★ Systems 3D Allocation | `CATSsaUserMap` | CATSSA_AP | onpremise,cloud GA | 76 | Systems 3D Allocation Basics; Data Information Panel; Creating and Editing Allocations; Routing Signals; Using the Spreadsheet; Reference Information: Knowle… |
| ★ Systems Space Reservation | `CATSsrUserMap` | CATSSR_AP | onpremise,cloud GA | 125 | Systems Space Reservation Basics; Data Information Panel; Working with Volumes; Managing Shapes; Creating Pathway Connection Points; Working with Pathway Bra… |
| Systems Architecture Design | `SadUserMap` | CATSAD_AP | onpremise,cloud | 342 | Systems Architecture Design Basics; Managing RFLP Systems; Defining Functions and Logical Components; Connecting Functions and Logical Components; Defining T… |
| Systems Structure Design | `CATSaxUserMap` | CATSAXE_AP,CATSAXC_AP | cloud GA | 78 | Systems Structure Design Basics; Tree; Defining Functions and Logical Components; Using Systems Structure Design with Other Apps; Replacing a Reference; Rout… |

### Systems Integration

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| Report Generation | `CATRgwUserMap` | CATRGW_AP | GA | 167 | Report Generation Basics; Introductory Concepts; Getting Started; Managing Report Output Formats; Adding Reports; Generating Reports; Modifying a Report; Upd… |
| Report Template Design | `CATRtwUserMap` | CATRTW_AP | GA | 365 | Report Template Design Basics; Introductory Concepts: Report Definition and Generation; Getting Started; Managing Report Templates; Editing Report Templates;… |
| Systems Experience Player | `PevUserMap` | CATPEV_AP | onpremise GA | 129 | Systems Experience Player Basics; Introductory Concepts; Navigating Models and Links; Comparing Elements in a Diff; About Scenario Documents; Editing 2D Pane… |
| Systems Experience Validation | `SevUserMap` | CATSEV_AP | onpremise GA | 133 | Systems Experience Validation Basics; Introductory Concepts; Navigating Models and Links; Comparing Elements in a Diff; Authoring a System Experience; About … |
| Systems Intelligence | `CATTriUserMap` | CATTRI_AP | cloud GA | 21 | Systems Intelligence Basics; Getting Started; Monitoring Traceability Metrics |
| Systems Synthesis | `CatTrlUserMap` | CATTRL_AP,CATTRLC_AP | onpremise,cloud GA | 155 | Systems Synthesis Basics; Navigating Models and Links; Searching For Objects; Computing Traceability; Analyzing Traceability; Comparing Elements and Links; R… |
| Systems Traceability | `TraUserMap` | CATTRA_AP,CATTRC_AP | onpremise,cloud | 243 | Systems Traceability Basics; Tutorials; Navigating Models and Links; Searching For Objects; Creating a Traceability System; Computing Traceability; Analyzing… |

### Systems Modeling and Execution

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| Behavior Experience | `SemUserMap` | CATSEM_AP | onpremise,cloud | 142 | Behavior Experience Basics; Managing Behavior Experience; Working with Models; Defining a Scenario; Running a Simulation; Analyzing Results; Comparing Simula… |
| Dymola Behavior Modeling | `DbmUserMap` | CATDBD_AP | onpremise,cloud | 392 | Dymola Behavior Modeling Basics; Working on Libraries Tutorial; About Dymola Behavior Modeling; Entering the Dymola Behavior Modeling App; Managing Display; … |
| Software Production Engineering | `CatEspUserMap` | CATESPC_AP | cloud,onpremise GA | 166 | Software Production Engineering Basics; Introductory Concepts; Getting Started; AUTOSAR Runnable Code Generation; C++ Builder Operations; Component Tester Op… |
| Systems Simulation Analysis | `CATSiaUserMap` | CATSIA_AP,CATSIAC_AP | cloud,onpremise GA | 88 | Systems Simulation Analysis Basics; Opening the Systems Simulation Analysis App; Managing Studies; Managing Cockpits; Managing Revisions; Displaying Document… |
| Systems Simulation Design | `CATSidUserMap` | CATSIDC_AP,CATSID_AP,CATSICS_AP | onpremise,cloud GA | 100 | Systems Simulation Design Basics; Opening the Systems Simulation Design App; Managing Study Templates; Managing Classes; Managing Cockpits; Managing Lifecycl… |

### Platform Common (3DEXPERIENCE TOC)

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| 3DEXPERIENCE Desktop Apps (공통 UI) | `ComUserMap` | - | - | 455 | Welcome Page; Desktop Apps Basics; Desktop Apps Advanced; 색인 |
| Enterprise Knowledge Language (EKL Reference) | `EKLRefMap` | - | onpremise,cloud | 458 | Tutorial: Enterprise Knowledge Language Overview; Variables; Types, Functions, and Methods; Operators; Control Flow Statements; Comments; Magnitude; Basic Ty… |
| PLM Components | `PLMModelersUserMap` | - | - | 313 | Basic PLM Objects; Readability Inheritance; Component Family Modeler; Configuration Modeler; Data Setup and Business Rules Modeler; Design Experience Modeler… |
| Desktop Apps Preferences | `PreferencesMap` | - | cloud,onpremise | 802 | Accessing Preferences; Searching for Preferences from the User Assistance Portal; Searching for Preferences from the Preferences Dialog Box; Common Preferenc… |

### 3D Design (SOLIDWORKS TOC, CATIA 공유)

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| ★ Drawings | `A3dDrwsUserMap` | CATDRWS_AP,SWXDRWS_AP | - | 582 | Drawing Basics; Managing Drawing Representation; Copying and Pasting Elements; Inserting an Object; Working with Sheets; Creating Views; Customizing View Con… |

### Admin (Fluid Systems)

| App | 폴더 | App ID | Scope | 토픽 | 1레벨 챕터(요약) |
|---|---|---|---|---:|---|
| Piping & Tubing Design Admin | `PipAdminMap` | - | onpremise,cloud | 193 | Basic Concepts; Set Up Procedure; Creating Piping/Tubing Objects; Creating Catalogs; Creating Line IDs; Working with Knowledge; Piping & Tubing File-based De… |
| Electrical Raceway Design Admin | `RcwAdminMap` | - | onpremise,cloud | 101 | Creating Raceway Objects; Creating Catalogs; Integration with Drafting; Working with Knowledge; Raceway Database Design Import; Raceway File-based Design Imp… |
| HVAC Design Admin | `HvaAdminMap` | - | onpremise,cloud | 132 | Creating HVAC Objects; Creating Catalogs; Create Line IDs; Working with Knowledge; HVAC File-based Design Import; HVAC Database Design Import; Integration wi… |

## 4. HWO 과제 관점 우선 앱 맵 (Derived)

| HWO 주제 | 우선 참조 앱 (폴더) |
|---|---|
| Piping / Fitting / Spool / ISOGEN | Piping & Tubing 3D Design (`PipUserMap`), 3D Part Design (`PipPartUserMap`), Systems Design/P&ID (`PleUserMap`), Admin/Catalog·Spec (`PipAdminMap`) |
| HVAC | `HvaUserMap`, `HvaPartUserMap`, `HleUserMap`, `HvaAdminMap` |
| Electrical / Cable Tray | `RcwUserMap`, `RcwPartUserMap`, `RcwAdminMap`, `EleUserMap`, `EhdAssemblyUserMap`, `EhdPartUserMap` |
| Support / Hanger | Hanger Design (`HgrUserMap`) — ※ Steel Outfitting Design(`SofUserMap`)은 목차 없음 |
| Accommodation | Accommodation Design (`AgtUserMap`), Insulation (`InsUserMap`) |
| Hull / Structure | Hull Form Modeling (`CatHfmUserMap`), Structure Functional Design (`SfdUserMap`), Structure Design (`SddUserMap`), Stiffened Structure Concept (`CATSscpUserMap`), Concept Structure Engineering (`CatcseUserMap`), Weld (`WdgUserMap`) |
| Space / Compartment | Space Referential (`SrsUserMap`), Space Allocation (`SplUserMap`), Systems Space Reservation (`CATSsrUserMap`) |
| Drawing / DXF Migration | Drafting (`GdrUserMap`), Multi-Discipline Drafting (`SdwUserMap`, Admin `SdwAdminMap`), Drafting Template Essentials (`CATDteUserMap`), Drawings (`A3dDrwsUserMap`) |
| Symbol | Symbol Design (`SymbUserMap`), 유체 공통 Design Symbol 토픽 |
| Catalog / Library / Vendor 3D Model | Component Family Definition (`Kt1UserMap`), Part Design (`PdgUserMap`), Engineering Templates (`MultiDisTempCaptUserMap`) |
| Logical Port / 3D Part 정의 | Piping/HVAC/Raceway **3D Part Design** (Port 정의), `CATDataInfoPanel-c-Port` |
| Rule / Automation (EKL) | EKL Reference (`EKLRefMap`), Knowledge Basics (`KwBasicsUserMap`), Engineering Rules Capture (`KwaUserMap`), Quality Rules (`KnowHowUserMap`, `KweUserMap`), Know-how Apps (`Apf/Are/Uid/Bkt/Kml`) |
| Weight | Weight Analysis — `WcgUserMap` 목차 없음, `wcg-*` 토픽이 유체 앱 폴더에 공유 수록 |

## 5. 확인 필요 / 누락 (Confirmed)

TOC에는 있으나 `structure.xml`이 없는 항목(설치 제외 또는 폴더 부재):

`AslUserMap`, `CAT3dcmUserMap`, `CATAprUserMap`, `CATBcsUserMap`, `CATGgrUserMap`, `D3DTempCaptUserMap`, `EewUserMap`, `LfsUserMap`, `RbdUserMap`, `SofUserMap`, `Tg1UserMap`, `VpeUserMap`, `WcgUserMap`, `X3dplawWidgetMap`, `X3dplayUserMap`, `XgdUserMap`

→ 해당 앱 문서가 필요하면 다른 언어팩/Cloud Doc 확인 필요.

## 6. 다음 단계 (Deep Indexing 트리거 예)

- "Piping Port/Spec 정의 방법" → `PipPartUserMap`, `PipAdminMap` 해당 토픽만 Deep Index → `MD/DEEP_INDEX/CATIA_PIPING.md`
- "Drafting Dimension/Symbol 매핑" → `GdrUserMap`, `SdwUserMap`, `SymbUserMap` → `MD/DEEP_INDEX/CATIA_DRAFTING.md`
- 앱별 전체 목차(2레벨)는 `MD/INDEX/CATIA_MANUAL_APP_TOC.md` 참조 (원본 재스캔 불필요).
