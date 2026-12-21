# -*- coding: utf-8 -*-
"""
HWO 선실 상세 요구사항 PDF 텍스트 추출 (사용자 PC에서 실행)

대상: Source\의장\SIL\Req from HWO\의장 아래 PDF 중
      Ceiling Panel / Wall Panel / Deck Covering / Stairway Unit / Steel Wall
결과: Claude\MD\DEEP_INDEX\Accom_Req_5PDF_Extract.md  (원본 PDF는 수정·복사하지 않음)

실행:
    python extract_accom_req_pdf.py
필요 패키지 (둘 중 하나):
    pip install pymupdf      (권장)
    pip install pypdf
"""
import os, re, sys, datetime

ROOT = r"D:\01.Proposal\04 Hanwha OCEAN\000.1HWO Pilot 2025\02.Project\Claude"
SRC = os.path.join(ROOT, r"Source\의장\SIL\Req from HWO\의장")
OUT = os.path.join(ROOT, r"MD\DEEP_INDEX\Accom_Req_5PDF_Extract.md")

# 파일명 키워드 (대소문자·공백 무시). 한글 파일명도 함께 검색
TOPICS = {
    "OUT-125 Ceiling Panel": [r"ceil", r"천장", r"천정"],
    "OUT-119 Wall Panel": [r"wall\s*panel", r"벽\s*판", r"벽체\s*판넬", r"wallpanel"],
    "OUT-124 Deck Covering": [r"deck\s*cover", r"데크\s*커버", r"바닥재"],
    "OUT-116 Stairway Unit": [r"stair", r"계단"],
    "OUT-126 Steel Wall": [r"steel\s*wall", r"강재\s*벽", r"스틸\s*월"],
}


def open_reader():
    try:
        import fitz  # PyMuPDF

        def read(path):
            doc = fitz.open(path)
            return [p.get_text("text") for p in doc]
        return read, "pymupdf"
    except ImportError:
        pass
    try:
        from pypdf import PdfReader

        def read(path):
            return [(pg.extract_text() or "") for pg in PdfReader(path).pages]
        return read, "pypdf"
    except ImportError:
        print("PDF 라이브러리가 없습니다. 'pip install pymupdf' 후 다시 실행하세요.")
        sys.exit(1)


def latest_revision(paths):
    """_R1, _R2 ... 가 있으면 가장 높은 Rev만 사용"""
    def rev(p):
        m = re.search(r"_R(\d+)", os.path.basename(p), re.I)
        return int(m.group(1)) if m else 0
    return sorted(paths, key=rev)[-1:] if paths else []


def main():
    if not os.path.isdir(SRC):
        print("폴더를 찾을 수 없습니다:", SRC); sys.exit(1)
    read, lib = open_reader()
    pdfs = []
    for dp, _, fs in os.walk(SRC):
        pdfs += [os.path.join(dp, f) for f in fs if f.lower().endswith(".pdf")]

    lines = [f"# 선실 상세 요구사항 PDF 추출 ({datetime.date.today()})", "",
             f"Source Folder: {SRC}", f"Extractor: {lib}", "Scan Status: DEEP_INDEXED (text only)", ""]
    found_any = False
    for topic, pats in TOPICS.items():
        hits = [p for p in pdfs if any(re.search(k, os.path.basename(p), re.I) for k in pats)]
        lines += [f"## {topic}", ""]
        if not hits:
            lines += ["- (해당 PDF를 찾지 못함 — 파일명을 알려 주세요)", ""]
            continue
        lines += ["- 후보 파일: " + " / ".join(os.path.basename(h) for h in hits), ""]
        for path in latest_revision(hits):
            found_any = True
            pages = read(path)
            lines += [f"### {os.path.basename(path)}  ({len(pages)} pages)", ""]
            for i, t in enumerate(pages, 1):
                t = re.sub(r"[ \t]+", " ", t).strip()
                lines += [f"#### p.{i}", "", t if t else "(텍스트 없음 — 이미지 페이지)", ""]
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))
    print("완료:", OUT)
    if not found_any:
        print("주의: 대상 PDF를 하나도 찾지 못했습니다. 폴더의 PDF 파일명 목록:")
        for p in pdfs:
            print("  ", os.path.relpath(p, SRC))


if __name__ == "__main__":
    main()
