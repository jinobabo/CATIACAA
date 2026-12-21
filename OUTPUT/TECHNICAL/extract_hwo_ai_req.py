# -*- coding: utf-8 -*-
"""
HWO AI 요구사항 추출 스크립트 (PC 로컬 실행용, 원본 Read-Only)
- 원본 파일은 읽기만 하고 수정/복사하지 않음
- 결과: MD/DEEP_INDEX/HWO_AI_REQ_EXTRACT.md (분석 Index, 원본 복제본 아님)

실행:
    pip install openpyxl   (이미 있으면 생략)
    python extract_hwo_ai_req.py
"""
import os, re, datetime
from openpyxl import load_workbook
from openpyxl.utils import column_index_from_string as ci

ROOT = r"D:\01.Proposal\04 Hanwha OCEAN\000.1HWO Pilot 2025\02.Project\Claude"
SIL = os.path.join(ROOT, r"Source\의장\SIL")
OUT_MD = os.path.join(ROOT, r"MD\DEEP_INDEX\HWO_AI_REQ_EXTRACT.md")

AI_ITEM = os.path.join(SIL, "AI Item.xlsx")
SIL_XLSM = os.path.join(SIL, "HWO_SCOPE_ITEM_LIST_CustomerReview.xlsm")
KEYWORD_FILES = [
    os.path.join(SIL, "HWO_NEXT_CAD_PLM_Implementation_Detail_Scope_Item_260606_리뷰3_YJG.xlsx"),
    os.path.join(SIL, "한화오션_차세대CAD_SOW(개발기술서)_V.25_KOR  ENG_최종_ER_20260529_.xlsx"),
]
AI_RE = re.compile(r"(?<![A-Za-z])AI(?![A-Za-z])|인공지능|LLM|RAG|Ontology|온톨로지|머신러닝|딥러닝|"
                   r"Machine Learning|Deep Learning|챗봇|Chatbot|생성형|GenAI|Copilot|Agent|에이전트|"
                   r"OCR|이미지 인식|자연어|추천|지능형", re.I)
MAXCELL = 300

def clean(v):
    if v is None:
        return ""
    s = str(v).replace("\r", " ").replace("\n", " / ").replace("|", "/").strip()
    return s[:MAXCELL] + ("…" if len(s) > MAXCELL else "")

def mtime(p):
    return datetime.datetime.fromtimestamp(os.path.getmtime(p)).strftime("%Y-%m-%d") if os.path.exists(p) else "N/A"

lines = []
w = lines.append
w("# HWO AI 요구사항 추출 — Deep Index (Raw Extract)\n")
w("```text")
w("Source File: Source/의장/SIL/AI Item.xlsx ; HWO_SCOPE_ITEM_LIST_CustomerReview.xlsm (L2=AI) ; Detail_Scope_Item_260606_리뷰3_YJG / SOW V.25 최종_ER (AI 키워드 행)")
w("Source Version: " + " ; ".join(f"{os.path.basename(p)}={mtime(p)}" for p in [AI_ITEM, SIL_XLSM] + KEYWORD_FILES))
w("Scan Status: DEEP_INDEXED (AI 범위 한정)")
w(f"Scan Date: {datetime.date.today()}")
w("Topics: AI, 실적선 검색, 규정 조회, 사양 디지털화, 자동 배치, 요구사항 분류")
w("Keywords: AI, LLM, RAG, Ontology, OCR, 추천, 자동화")
w("```\n")

# 1) AI Item.xlsx : 전체 덤프 (작은 파일)
w("## 1. AI Item.xlsx (전체 비어있지 않은 행)\n")
if os.path.exists(AI_ITEM):
    wb = load_workbook(AI_ITEM, read_only=True, data_only=True)
    for ws in wb.worksheets:
        w(f"### Sheet: {ws.title}\n")
        n = 0
        for r_i, row in enumerate(ws.iter_rows(values_only=True), 1):
            cells = [clean(c) for c in row]
            while cells and not cells[-1]:
                cells.pop()
            if any(cells):
                w(f"- R{r_i}: " + " | ".join(cells))
                n += 1
        w(f"\n(rows: {n})\n")
    wb.close()
else:
    w("- 파일 없음\n")

# 2) SIL xlsm : L2 == AI 구간
w("## 2. SIL CustomerReview — L2 = AI 구간\n")
COLS = ["A", "F", "L", "O", "P", "Z", "AC", "AD", "AE", "AF", "AG", "AH", "AI"]
HDR = ["L2", "L3", "L4", "L5 ITEM", "Description", "DS BP/ER", "Trigram", "OOTB", "Conf", "Custo", "Confid", "Func", "Tech"]
if os.path.exists(SIL_XLSM):
    wb = load_workbook(SIL_XLSM, read_only=True, data_only=True, keep_vba=False)
    ws = wb["SCOPE ITEM LIST (SIL)"] if "SCOPE ITEM LIST (SIL)" in wb.sheetnames else wb.worksheets[2]
    idx = [ci(c) - 1 for c in COLS]
    cur_l2 = ""
    w("| Row | " + " | ".join(HDR) + " |")
    w("|" + "---|" * (len(HDR) + 1))
    n = 0
    for r_i, row in enumerate(ws.iter_rows(min_row=8, values_only=True), 8):
        a = clean(row[0]) if row else ""
        if a:
            cur_l2 = a
        if re.fullmatch(r"(?i)\s*AI\s*", cur_l2 or "") or (cur_l2.upper().startswith("AI") and len(cur_l2) < 15):
            vals = [clean(row[i]) if i < len(row) else "" for i in idx]
            if any(vals[1:]) or vals[0]:
                w(f"| {r_i} | " + " | ".join(vals) + " |")
                n += 1
    w(f"\n(rows: {n})\n")
    wb.close()
else:
    w("- 파일 없음\n")

# 3) Scope Item / SOW : AI 키워드 포함 행
w("## 3. Scope Item / SOW — AI 키워드 포함 행\n")
for p in KEYWORD_FILES:
    w(f"### {os.path.basename(p)}\n")
    if not os.path.exists(p):
        w("- 파일 없음\n")
        continue
    wb = load_workbook(p, read_only=True, data_only=True)
    for ws in wb.worksheets:
        hits = []
        header = None
        for r_i, row in enumerate(ws.iter_rows(values_only=True), 1):
            cells = [clean(c) for c in row]
            if header is None and sum(1 for c in cells if c) >= 5 and r_i <= 15:
                header = cells
            txt = " ".join(cells)
            if AI_RE.search(txt):
                while cells and not cells[-1]:
                    cells.pop()
                hits.append(f"- R{r_i}: " + " | ".join(c for c in cells if c))
        if hits:
            w(f"#### Sheet: {ws.title} (hits: {len(hits)})")
            if header:
                w("- HEADER: " + " | ".join(c for c in header if c))
            lines.extend(hits[:200])
            if len(hits) > 200:
                w(f"- … {len(hits) - 200} more rows omitted")
            w("")
    wb.close()

os.makedirs(os.path.dirname(OUT_MD), exist_ok=True)
with open(OUT_MD, "w", encoding="utf-8") as f:
    f.write("\n".join(lines))
print("Saved:", OUT_MD)
print("Size:", os.path.getsize(OUT_MD), "bytes")
