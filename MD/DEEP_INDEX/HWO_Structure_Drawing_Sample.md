---
Source File: Source/의장/SIL/Req from HWO/구조/구조도 Sample.zip (1.pdf, 2.pdf, 3.pdf) + 사용자 제공 「Drawing Symbol standard」 표 (2026-11-12 채팅 이미지)
Source Type: PDF (A3 가로 1224x792pt, 각 1장) + 이미지
Scan Status: KEY_INDEXED (3.pdf DEEP — 표기 규칙)
Scan Date: 2026-11-12
Topics: 구조 도면 표기, Trans. Web Section, Longi Elevation, 선 종류 표준
Keywords: TYP. TRANS. WEB SECTION, LONGI. SLOT, STB*, STC*, STC#, TG#-8, FB(T), "AH", OFF C.L., T.B, R150, Thick Solid, Thin Dash, 양끝 화살표
---
# 구조도 Sample — 표기 규칙 인덱스

| 파일 | 내용 |
|---|---|
| 1.pdf | L12 LONGITUDINAL BULKHEAD ELEVATION (선 전체 길이, FR67~FR135, Longi 치수표 `L62 : 350x12+175x25 FB(T) "AH"` 형식) |
| 2.pdf | 상세 모음 (DETAIL OF BILGE KEEL, POSITION & SIZE OF INTERMEDIATE STIFF., CARLING, TUG MARK 등) |
| 3.pdf | **TYP. TRANS. WEB SECTION** (FR. SPACE : 5110) + DET."9-A", KNUCKLE DET., ## MARK DET., WELDING TABLE |

## 3.pdf 표기 규칙 [Confirmed]
- 제목: 대문자 + 이중 밑줄, 아래에 `FR. SPACE : 5110`
- 노트: `LONGI. SLOT : - UPPER DECK IN COT : STB* EXCEPT AS SHOWN. - OTHERS : STC* OR STC# EXCEPT AS SHOWN.` → AM scheme CUT 형식(STB*, STC*, TG#-8)이 도면 표기에도 그대로 쓰임
- 판 두께·재질: `15.0`, `(15.0"AH")`, `19.0"AH"` — 두께 + 따옴표 재질, 괄호는 대안/다른 위치
- 보강재: `225x15 FB`, `400x47(T)"AH"`, `T.B`(Tripping Bracket); 끝 근처 `S18`, `R` 표기(의미 미확인)
- 구멍: 타원/라운드 + 크기 `680x800`, `600x800`, `500x700`
- 위치: `11040 OFF C.L.`, `7360(L8) OFF C.L.`, Longi 번호(11 10 09 …) 판 가장자리 위, C.L. 기호
- 코너: `R150 (DECK TYP.)`, `R5000`, `R3000`; 용접 기호·치수선(화살표), 스트로크 폰트 대문자

## Drawing Symbol standard (선 종류) [Confirmed — 사용자 제공 표]
| 선 | 기호 | 용도 |
|---|---|---|
| Thick Solid | ─ | Outside of Hull, Sectional Area of plate·Profiles |
| Thick Solid ↔ | 양끝 화살표 | Web Frame, Other Strong members on Front Side |
| Thin Solid | ─ (Seam은 ▷) | Seam Line, Outlines of Flanges of Web and Bracket, Section Line |
| Thin Solid ↔ | 양끝 화살표 | Longitudinal, Frame of Beam on Front Side, Dimension Leader |
| Thick Dash | - - - | Bulk Head, Bracket, Floor, Girder on Back Side |
| Thin Dash | ‐‐‐ | Compartment line on Back Side |
| Thin Dash ↔ | 양끝 화살표 | Longitudinal, Frame or Beam on Back Side |

## 사용
- OUTPUT/DEMO/HWO_AM_Hull_Scheme_to_SFD_Demo_v15_CATIA-UI.html 「구조 도면 (Frame)」: 보강재 = Thin Solid↔(앞면)/Thin Dash↔(뒷면), Seam = Thin Solid ▷, Flange = Thin Solid
