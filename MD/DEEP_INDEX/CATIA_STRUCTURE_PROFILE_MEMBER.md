---
Source File: D:\Program\Korean — SddUserMap (Structure Design), DelDstUserMap (DELMIA Heavy Industry Structure Fabrication)
Source Type: HTML Help pages (본문 Deep Scan)
Source Version: R2026x GA
Scan Status: DEEP_INDEXED (Profile/Member 생성·수정·Handle, Profile 제작정보/XML 범위)
Scan Date: 2026-09-24
Last Deep Scan Date: 2026-09-24
Topics: Profile, Member, Beam, Stiffener, Limit Type, Miter, Break Profile, Twist, EndCut, Handle, Part Planning, Workshop Document, Profile XML, Job Order
Used by: OUTPUT/STORYBOARD_STEP/...OUT-103..._V2.pptx, _V3.pptx (Fit/Gap vs HWO Req PDF)
Note: Steel Outfitting Design(SofUserMap)는 이 설치본에 structure.xml 없음 → Structure Design 문서로 대체
---

# Structure Design — Profile(Member) Deep Index

## 생성 (Confirmed, SddUserMap)
- Member 명령 4종 (Function 섹션): Point Length / Point Limit / Point to Point / Curve / Reference Supports. (sdd-t-Beams-*.htm)
- 공통 패널: Material & Orientation(Material, Standard, Shape, Size — material-section table; 없으면 More…로 parametric section 검색), Anchor Point(molded convention resource), Angle, Twist Option, Raw Material Toolbox; Type & Name(dictionary, Automatic 명명); Geometry; Limits(Start/End, Offset, Normal Offset, Limit Type, EndCut).
- Point to Point: Chain mode로 연속 생성(이전 끝점 = 다음 시작점). Curve: Line/Polyline/Curve/Sketch 선택·즉석 생성, 구간별 Beam 생성.
- Structure Resources Manager(Operation): Data Setup Resource 로드/언로드. (sfd-t-StructureResources-Manipulate.htm)
- Section 관리(Admin): Section Reference, Sketching Profiles, Anchor Points, Generic Section → Resolved Sections, Parametric Section. (sfd-m-ad-Section-sb.htm)

## Limit Type (Confirmed, sfd-c-Beams-About.htm)
Short Point, Long Point, Weld, Metal To Metal, **Miter**(두 Profile 상호 절단, Shortcut toolbar에서 남길 쪽 화살표 선택), Web Weld, Flange Weld, Limit Trace, Up to Limit, Short Weld, Up-to Contact. Extremity 연장 최대 원 Trace 30%. Normal Offset → Offset 순서 적용. 한계 Profile 변경 시 Update Limits 수동.

## 수정 (Confirmed)
- Edit: 객체 선택 → Shortcut toolbar > Member/Stiffener, 다중 편집. (sfd-t-Edit.htm)
- Break Profile(Operation): 절단 객체(Plane/Curve/Surface/Stiffener/Plate), 저장 필요, 최초 교차점 기준, Detailing feature 재라우팅. (sfd-t-SplittingObjects-BreakStiffener.htm)
- Twist Option: Constant / Linear; Polyline Member 불가, Twisted Member Break 불가. (sdd-t-Beams-Twist.htm)
- EndCut(Detail): Define/Edit EndCut, Endcut table(Data Setup), Linked to reference, D2/D3, G/Gt. (sdd-t-Connections-EndCut.htm, ModifyEndcut)
- Profile Trim(Operation): Trim object로 복수 Member 이음부 Extremity 제한. (sdd-t-Member-Trim.htm)

## Handle (Confirmed, sfd-r-ui-Manipulator.htm)
Extremity Handle(끝단명·Spec 표시, 드래그로 Offset), Length Translation Handle(눈금자), Angle Handle(기본 1deg, Change step). 닫힌 contour Profile은 Handle 없음. 다중 편집 시 1개만 표시. Show/Hide Anchor Point, Flip Flange Orientation.

## 제작/NC (Confirmed, DELMIA DelDstUserMap)
- Part Planning(Authoring) → Manufactured Part/IPM, Update IPM, Simplified mode.
- Edit Features: 제작 Start/End(BSU), Margin, Edge Preparation(Web/Flange 독립).
- Extract Workshop Documents: Plate/Profile Fab Sketch, Profile/Plate Template XML, IBC 등. Profile XML Format: Generic / HGG (Preferences).
- Generic Profile XML v2: Reference Point, EndCut Zero Point(DistanceFromStart), Length 등 로봇 가공용 정보.
- Profile Fab Sketch: Zero Point 기준 치수, Opening 위치, Marking Table(Pos X/Y, Angle).
- Profile Job Order List: Manage Profile Job Order → Edit Columns(Material/Section) → Export(.csv + XML, Export Updated XMLs only), XML은 Workshop Document로 첨부.

## HWO OUT-103 매핑 (Derived)
| UC Step | 기능 | 비고 |
|---|---|---|
| 1 Spec·SCTN/GENSEC 옵션 | Member Material & Orientation, Limit Type(Miter 등), Profile Trim | SCTN/GENSEC·Single/Split/Radius 1:1 없음 |
| 2 경로 지정·Routing | Member Point to Point(Chain)/Point Length/Curve | |
| 3 Modify | Edit, Offset(Extend), Break Profile(Split), Twist(Beta), EndCut, Profile Trim | Merge/Fillet 미확인 |
| 4 Handler | Extremity/Length/Angle Handle, Anchor Point, Flip | 1/2Direction 명칭 상이 |
| 5 NC 추출 | DELMIA Part Planning → Extract Workshop Documents(Profile XML) | CATIA 범위 밖 |
| 6 절단 설비 전달 | Profile Job Order List Export | 설비 I/F Custom./ER |

## HWO 요구사항 PDF Fit/Gap (Derived, 2026-09-24 추가)
Source Req: Claude/의장/SIL/Req from HWO/의장/Profile 모델링 & Modify(Routing) 기능.pdf (p1-5, 전용 Section 패널 UI)
추가 확인 매뉴얼: ComUserMap/exp3dbasics-c-Robot, com-t-Robot-EditCommand, com-t-Robot-RobotSnap; SddUserMap/sdd-t-SFE-Create, sfd-c-Stiffener-FreeEdgeStiffener-About, sdd-c-ui-Toolboxes, sdd-t-Beams-PointandLimit

| 판정 | 항목 |
|---|---|
| OOTB | Spec 설정, Single/연속(Chain mode), Undo, Handler 생성, Done, Extend with value(Limit Offset), Extend to position(Limit), Endcut, Miter(Limit Type/Profile Trim), Trace PANE edge(Stiffener on Free Edge), Delete, Pick/Value 위치(Robot Edit), 1Direction(Length Handle), Handler 이동·회전(Robot), NC 추출(DELMIA) |
| Partial | SCTN/GENSEC 설정(별도 명령), Miter 생성시 자동 연결, Move SCTN end, Snip(EndCut table 유형), Edit Beta-angle(증분 반복), Split(기준점 클릭), Snap to Point, 절단 설비 전달 |
| Gap | GENSEC Split, Radius 입력, Set Pos, Edit GENSEC/Fillet, Merge, 2Direction Handler, 전용 통합 UI, NC 포맷 변환, 설비 전송 I/F |
