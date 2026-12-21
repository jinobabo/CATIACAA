```text
Source File: Source/01.의장SpecCata/outf/stru/data/*.txt (121), outf/*.xlsx (3, MS-RMS DRM 보호 → 판독 불가)
Source Type: AVEVA Outfitting 설계 DATAL (STRUCTURE / FRMWORK / SCTN / PANEL / GENSEC / FIXING …)
Scan Status: DEEP_INDEXED (구조·속성 보유율, 전 파일)
Scan Date: 2026-11-10
Topics: 철의장 DATAL 단독 3DEXPERIENCE 재생성 가능 여부
Keywords: SCTN, SPRE, POSS/POSE, JUSL, BANG, DRNS/DRNE, GTYP, DESP, SNODE, SJOINT, CUTP, JOIS/JOIE, FITTING, NXTRUSION ECUT, TMPLATE, :TMPL_REF, PANEL, PLOOP HEIG, PAVERT FRAD, GENSEC SPINE CURVE, Dynamic Rule, :DWZ*
Cloud copy: 분석 후 삭제 (21장)
```

# 철의장 DATAL 구조 (재스캔 방지 캐시)

## 1. 규모 [C]
- 121 파일, NEW 요소 37,376 / OLD 3,182, 최대 깊이 8. 최상위 = STRUCTURE 121 (파일당 1).
- 계층: STRUCTURE → FRMWORK(207) → SCTN 1,721 / PANEL 436(+TMPLATE 내 35) / FIXING 286 / GENSEC 68
  - SCTN → SNODE 974 → SJOINT 782 / SCTN → FITTING 808 → TMPLATE / SCTN → CMFITTING 103 / SCTN → DDSE 150
  - PANEL → PLOOP 482 → PAVERT 2,115 / PANEL → NXTRUSION 197 (개구)
  - GENSEC → SPINE → POINSP 152 / CURVE 84 (곡 부재)
  - TMPLATE 861 → NXTRUSION 846 / EXTRUSION 405 / CYLINDER 279 / POLYHEDRON 165(POLFACE 2,570) / DRAWING 520 / DPSET 52

## 2. SCTN (형강) 속성 보유율 [C]
- SPRE·POSS·POSE·JUSL 100%, DRNS/DRNE 88%, BANG 60% (미지정 = 0°로 추정 [E]), GTYP 87% (ANG 1,292 / TUBE 98 / FBAR 93 / BOX 15 / BEAM 1), DESP 70% (예 `DESP 50 50 6 0 50 0` = 단면 치수), MEML 27%.
- MATR 직접 지정 거의 없음 (OLD SCTN 5) → 재질은 SPRE 이름 접미어(.SS400 / .SPP)에서.
- SPRE 서로 다른 단면 28종뿐 (SEA75X9.SS400 353, SFB50X4.5.SS400 303, SEA65X6.SS400 218 …). 구조 카탈로그 DATAL은 미제공(표준 폴더는 REV만).
- UDA: :DWZCOLOR, FUNC, DESC.

## 3. 끝단·Joint·가공 [C]
- SNODE(ZDIS, PURP CUTB) → SJOINT(CUTP, JLIN, POSL, SPRE 전부 `/PSM-CUTBACK/ANGLE-JOIN/SPCO`). OLD SCTN의 JOIS/JOIE로 부재 간 연결(148) 명시.
- 끝단 형상: NXTRUSION PURP ECUT 309 + CMFITTING(PURP ECUT) 103 → 명시적 음형상(Loop+Vertex+FRAD).
- FITTING 808: HOLE 304, SNIP 163(Start/End), PAD(START/END) 111 — DESP로 치수(예 `18mm 100mm`), ZDIS로 위치.

## 4. PANEL (판) [C]
- POS 100%, ORI 93%, SPRE 87% (`/10T.SS400` = 두께·재질), PLOOP HEIG 98% (두께), SJUS, PAVERT POS 90% + FRAD 22% (모서리 R). PANEL 내 NXTRUSION 197 = 개구/절결. PURP PAD 91.

## 5. GENSEC (곡 부재) [C]
- 68: SPRE, POS, ORI, JUSL 100%. SPINE → POINSP(POS) + CURVE(CURTYP FILL, RADI) → 경로 재현 가능.

## 6. Template [C]
- TMPLATE 861 인스턴스가 형상을 직접 포함 (NXTRUSION/EXTRUSION/CYLINDER/POLYHEDRON). :TMPL_REF로 라이브러리 30종 참조 (BOLT/NUT/FLANGE/EYE PLATE …). 라이브러리 정의(파라미터)는 미포함.
- POLYHEDRON 165 (POLFACE 2,570) = Facet 형상 → Native B-Rep 변환 시 다면체 그대로.

## 7. 연관 규칙 [C]
- Dynamic Rule 729: OLD NXTRUSION POS/ORI 597, OLD FITTING ZDIS(= CUTL OF SCTN) 202, OLD SCTN POSS/POSE 130 (`ATTRIB POS OF =refno`). 참조 대상은 DB refno → 다른 DB(선체·배관 등) 요소면 해석 불가. 현재 값은 모두 있음 → 정적 재생성 가능, 연관성은 재정의 필요 [D].

## 8. 생산 속성 [C]
- STRUCTURE/FRMWORK UDA: :DWZWeight, :DWZWPCode, :DWZZone, :DWZInstStage/Method, :DWZOutPaint, :DWZRouteCode, :DWZBlock, :DWZUnitNo, :PSMType, :DWPWPKG/XPKG, DDATA(Material Number/Code).

## 9. 판정 [D]
- 철의장은 DATAL만으로 **형상·배치·속성 재생성 가능** (SCTN·PANEL·GENSEC·끝단·Hole·Snip·Template 형상 모두 명시).
- 보완: ① 단면 28종 + Joint Spec 1종 매핑표(카탈로그 DATAL 미제공, 수작업 가능) ② Template 라이브러리 30종 정의(파라메트릭 원할 때) ③ Dynamic Rule 연관성 재정의 ④ POLYHEDRON 다면체 형상 처리 규칙.
- outf/*.xlsx 3개는 Microsoft RMS(DRM) 보호 → DRM 해제본 필요.
