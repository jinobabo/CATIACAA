import copy, os, re, json, math, collections
from pptx import Presentation
from pptx.util import Inches, Pt, Emu
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from openpyxl import load_workbook
from PIL import Image, ImageFont
import items_pip as items, imgs_pip as imgs
items.I = items.I_PIP

A = '{http://schemas.openxmlformats.org/drawingml/2006/main}'
P = '{http://schemas.openxmlformats.org/presentationml/2006/main}'
R = '{http://schemas.openxmlformats.org/officeDocument/2006/relationships}'
SRC = '/mnt/user-data/uploads/Claude/OUTPUT/HWO_Outfitting_UseCase_Specification_ER_Remaining88_v1_KR_EN.xlsx'
V1DIR = '/mnt/user-data/uploads/Claude/OUTPUT/STORYBOARD_ER88'
V4 = '/mnt/user-data/uploads/Claude/OUTPUT/STORYBOARD_STEP/HWO_VC_D6.01_StoryBoard_Outfitting_OUT-184_Illumination Calculation_V4.pptx'
IMGBASE = '/mnt/user-data/uploads/Korean/'
OUT = '/mnt/user-data/outputs/STORYBOARD_ER88_V2'
os.makedirs(OUT, exist_ok=True)
os.makedirs('/home/claude/imgcache', exist_ok=True)
HTMMAP = json.load(open('/mnt/user-data/uploads/Claude/OUTPUT/STORYBOARD_ER88/_build/htmmap.json'));HTMMAP.update(items.HTM)
COL = {'OOTB': '00875A', 'Partial': 'E88E00', 'Gap': 'C00000'}
BADGE = {'OOTB': 'OOTB', 'Partial': 'Partial', 'Gap': 'Gap → 개발'}
FONT = 'Arial Narrow'

CJK = ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc', 100, index=1)
LAT = ImageFont.truetype('/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Regular.ttf', 100) if os.path.exists('/usr/share/fonts/truetype/liberation/LiberationSansNarrow-Regular.ttf') else ImageFont.truetype('/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf', 100)

def tw(s, pt):
    return sum((CJK if ord(c) > 0x2E80 else LAT).getlength(c) for c in s) / 100 * pt / 72 * 1.08

def nlines(text, pt, width):
    total = 0
    for para in text.split('\n'):
        lines, cur = 1, ''
        for w in para.split(' '):
            cand = (cur + ' ' + w) if cur else w
            if tw(cand, pt) <= width: cur = cand; continue
            if cur: lines += 1
            cur = w
            while tw(cur, pt) > width:
                i = len(cur)
                while i > 1 and tw(cur[:i], pt) > width: i -= 1
                cur = cur[i:]; lines += 1
        total += lines
    return total

# ---------------- data ----------------
wb = load_workbook(SRC, read_only=True)
def rows(ws):
    it = ws.iter_rows(values_only=True); h = next(it)
    return [dict(zip(h, r)) for r in it if r[0]]
UC = {r['UC ID']: r for r in rows(wb['UC List'])}
ST = collections.defaultdict(list)
for r in rows(wb['Step']): ST[r['UC ID']].append(r)

def trunc(s, n):
    s = str(s or '').strip()
    return s if len(s) <= n else s[:n - 1] + '…'

def safe_name(s):
    s = re.sub(r'[\\/:*?"<>|]', '', s).strip(); s = re.sub(r'\s+', ' ', s)
    return s[:40].rstrip()

# ---------------- pptx helpers ----------------
def set_runs_text(txBody, text, size=None, color=None, bold=None):
    """keep first run formatting; text may contain \n -> paragraphs"""
    ps = txBody.findall(A + 'p')
    p0 = ps[0]
    for p in ps[1:]: txBody.remove(p)
    r0 = p0.find(A + 'r')
    if r0 is None:
        r0 = copy.deepcopy(etree_r()); p0.append(r0)
    for el in list(p0):
        if el.tag in (A + 'r', A + 'br', A + 'fld') and el is not r0: p0.remove(el)
    rpr = r0.find(A + 'rPr')
    if rpr is not None:
        rpr.attrib.pop('err', None)
        if size: rpr.set('sz', str(int(size * 100)))
        if bold is not None: rpr.set('b', '1' if bold else '0')
        if color:
            for sf in rpr.findall(A + 'solidFill'): rpr.remove(sf)
            sf = rpr.makeelement(A + 'solidFill', {}); c = sf.makeelement(A + 'srgbClr', {'val': color}); sf.append(c)
            rpr.insert(0, sf)
    lines = text.split('\n')
    r0.find(A + 't').text = lines[0]
    last = p0
    for ln in lines[1:]:
        np_ = copy.deepcopy(p0)
        for el in list(np_):
            if el.tag == A + 'r' and el is not np_.find(A + 'r'): np_.remove(el)
        np_.find(A + 'r').find(A + 't').text = ln
        last.addnext(np_); last = np_

def etree_r():
    from lxml import etree
    return etree.fromstring('<a:r xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main"><a:rPr lang="ko-KR"/><a:t/></a:r>')

def clone_slide(dst, src_slide, layout_name):
    lay = [l for l in dst.slide_layouts if l.name == layout_name][0]
    s = dst.slides.add_slide(lay)
    tree = s.shapes._spTree
    for el in list(tree):
        if el.tag in (P + 'sp', P + 'graphicFrame', P + 'grpSp', P + 'pic', P + 'cxnSp'): tree.remove(el)
    for el in src_slide.shapes._spTree:
        if el.tag in (P + 'sp', P + 'graphicFrame', P + 'grpSp', P + 'cxnSp'):
            tree.append(copy.deepcopy(el))
    return s

def move_slide(prs, slide, new_idx):
    lst = prs.slides._sldIdLst
    ids = list(lst)
    for e in ids:
        if prs.slides.part.related_part(e.get(R + 'id')) is slide.part:
            lst.remove(e); lst.insert(new_idx, e); return

def delete_slide(prs, idx):
    lst = prs.slides._sldIdLst
    e = list(lst)[idx]
    prs.part.drop_rel(e.get(R + 'id')); lst.remove(e)

def textbox(slide, x, y, w, h, text, size, color='262626', bold=False, anchor='t', align=None, runs=None):
    tb = slide.shapes.add_textbox(Inches(x), Inches(y), Inches(w), Inches(h))
    tf = tb.text_frame; tf.word_wrap = True
    tf.margin_left = tf.margin_right = Emu(27432); tf.margin_top = tf.margin_bottom = Emu(9144)
    tf.vertical_anchor = {'t': MSO_ANCHOR.TOP, 'm': MSO_ANCHOR.MIDDLE, 'b': MSO_ANCHOR.BOTTOM}[anchor]
    paras = runs if runs else [[(text, color, bold)]]
    for i, para in enumerate(paras):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        if align: p.alignment = align
        for (t, c, b) in para:
            r = p.add_run(); r.text = t
            r.font.size = Pt(size); r.font.name = FONT; r.font.bold = b
            r.font.color.rgb = RGBColor.from_string(c)
    return tb

def rect(slide, x, y, w, h, fill, line=None, shape=MSO_SHAPE.RECTANGLE):
    s = slide.shapes.add_shape(shape, Inches(x), Inches(y), Inches(w), Inches(h))
    s.fill.solid(); s.fill.fore_color.rgb = RGBColor.from_string(fill)
    if line: s.line.color.rgb = RGBColor.from_string(line); s.line.width = Pt(0.5)
    else: s.line.fill.background()
    s.shadow.inherit = False
    return s

def img_file(rel):
    src = IMGBASE + rel
    out = '/home/claude/imgcache/' + rel.replace('/', '__').rsplit('.', 1)[0] + '.png'
    if not os.path.exists(out):
        im = Image.open(src)
        try: im.seek(0)
        except Exception: pass
        im.convert('RGB').save(out)
    return out

def add_image(slide, path, x, y, w, h):
    im = Image.open(path); pw, ph = im.size
    nat_w, nat_h = pw / 96, ph / 96
    sc = min(w / nat_w, h / nat_h, 2.5)
    iw, ih = nat_w * sc, nat_h * sc
    slide.shapes.add_picture(path, Inches(x + (w - iw) / 2), Inches(y + (h - ih) / 2), Inches(iw), Inches(ih))

# ---------------- card ----------------
def card(slide, x, y, w, h, uid, idx, it):
    step, name, st, func, htm, req, dev, pg = it
    rect(slide, x, y, w, h, 'FFFFFF', 'BFBFBF')
    rect(slide, x, y, w, 0.24, 'E6EEF6')
    textbox(slide, x + 0.02, y + 0.01, w - 0.72, 0.22, trunc(name, int((w - 0.75) * 15)), 7.5, '005386', True, 'm')
    b = rect(slide, x + w - 0.68, y + 0.04, 0.64, 0.16, COL[st], shape=MSO_SHAPE.ROUNDED_RECTANGLE)
    tf = b.text_frame; tf.margin_left = tf.margin_right = tf.margin_top = tf.margin_bottom = 0
    tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    p = tf.paragraphs[0]; p.alignment = PP_ALIGN.CENTER; r = p.add_run(); r.text = BADGE[st]
    r.font.size = Pt(6.5); r.font.bold = True; r.font.name = FONT; r.font.color.rgb = RGBColor.from_string('FFFFFF')
    im = imgs.M.get((uid, idx)) if st != 'Gap' else None
    bx, by, bw, bh = x + 0.04, y + 0.27, w - 0.08, h - 0.30
    if im:
        lines = [[('■ CATIA 표준: ', '262626', True), (func, '262626', False)]]
        if st == 'Partial':
            lines.append([('■ 개발 필요: ', 'C00000', True), (dev, 'C00000', False)])
        th = 0.13 * sum(nlines(''.join(t for t, _, _ in l), 6.5, bw - 0.06) for l in lines) + 0.04
        textbox(slide, bx, by, bw, th, '', 6.5, runs=lines)
        cap = imgs.M[(uid, idx)][1] + (' (가장 가까운 그림)' if imgs.M[(uid, idx)][2] else '')
        add_image(slide, img_file(im[0]), bx, by + th + 0.02, bw, bh - th - 0.22)
        textbox(slide, bx, y + h - 0.20, bw, 0.18, cap, 5.5, '7F7F7F', align=PP_ALIGN.CENTER)
    else:
        if st == 'Gap':
            paras = [[('■ 요구사항', 'C00000', True)], [('- ' + req, '262626', False)],
                     [('■ CATIA 현황', 'C00000', True)], [('- 표준 기능 없음', '262626', False)],
                     [('■ 개발 필요', 'C00000', True)], [('- ' + dev, '262626', False)]]
        else:
            paras = [[('■ CATIA 표준', COL[st], True)], [('- ' + func, '262626', False)],
                     [('■ 요구사항', COL[st], True)], [('- ' + req, '262626', False)]]
            if st == 'Partial':
                paras += [[('■ 개발 필요', 'C00000', True)], [('- ' + dev, 'C00000', False)]]
            paras += [[('※ 매뉴얼 해당 페이지에 화면 그림 없음 (본문 기준 판정)', '7F7F7F', False)]]
        size = 7.5 if w > 4 else 6.5
        textbox(slide, bx, by, bw, bh, '', size, runs=paras)

def flow_card(slide, x, y, w, h, s):
    rect(slide, x, y, w, h, 'FFFFFF', 'BFBFBF'); rect(slide, x, y, w, 0.24, 'E6EEF6')
    textbox(slide, x + 0.02, y + 0.01, w - 0.1, 0.22, s['Step 명 (KR)'], 7.5, '005386', True, 'm')
    paras = [[('■ Step 설명', '005386', True)], [('- ' + s['Step 설명 (KR)'], '262626', False)],
             [('■ 비고', '005386', True)], [('- 이 Step에 매핑된 별도 HWO 요구 항목 없음 (Flow 연결 Step)', '262626', False)]]
    textbox(slide, x + 0.04, y + 0.27, w - 0.08, h - 0.3, '', 7.5, runs=paras)

def grid(n, x0=0.47, y0=1.60, W=6.72, H=3.30, g=0.08):
    if n <= 1: return [(x0, y0, W, H)]
    if n == 2: c, r = 2, 1
    elif n <= 4: c, r = 2, 2
    else: c, r = 3, 2
    cw, ch = (W - g * (c - 1)) / c, (H - g * (r - 1)) / r
    return [(x0 + (i % c) * (cw + g), y0 + (i // c) * (ch + g), cw, ch) for i in range(n)]

# ---------------- table helpers ----------------
def fill_table(gf, data):
    tbl = gf._element.find('.//' + A + 'tbl')
    trs = tbl.findall(A + 'tr')
    tmpl = copy.deepcopy(trs[1])
    for tr in trs[1:]: tbl.remove(tr)
    for row in data:
        tr = copy.deepcopy(tmpl)
        for tc, (val, color, bold) in zip(tr.findall(A + 'tc'), row):
            set_runs_text(tc.find(A + 'txBody'), val, color=color, bold=bold)
        tbl.append(tr)
    gf.height = Emu(173736 * (len(data) + 1))

def cell_text(table, r, c, text):
    set_runs_text(table.cell(r, c)._tc.find(A + 'txBody'), text)

# ---------------- build ----------------
src = Presentation(V4)
S_FIT, S_STEP = src.slides[2], src.slides[4]
report = []

def build(uid):
    uc = UC[uid]; no = int(uc['NO']); name = str(uc['Task Name (EN)']).strip()
    fn1 = f'HWO_VC_D6.01_StoryBoard_Outfitting_OUT-{no:03d}_{safe_name(name)}_V1.pptx'
    prs = Presentation(os.path.join(V1DIR, fn1))
    its = items.I[uid]
    steps = sorted(ST[uid], key=lambda s: int(s['Step']))
    pdf = str(uc['요구사항 문서 / Requirement Doc'] or '-').replace(' (관련 문서 / related doc)', '')
    title = f'USE CASE : {no}. {name}'
    # --- Fit/Gap slide
    fs = clone_slide(prs, S_FIT, S_FIT.slide_layout.name)
    shp = {s.name: s for s in fs.shapes}
    for s in fs.shapes:
        if s.is_placeholder: set_runs_text(s._element.txBody, title, size=(11 if len(title) > 80 else 15 if len(title) > 66 else None))
    rowsd = [[(str(i + 1), '262626', False), (it[1], '262626', False), (it[3], '262626', False), (BADGE[it[2]], COL[it[2]], True)] for i, it in enumerate(its)]
    half = math.ceil(len(rowsd) / 2)
    fill_table(shp['Table 3'], rowsd[:half])
    if rowsd[half:]: fill_table(shp['Table 4'], rowsd[half:])
    else: fs.shapes._spTree.remove(shp['Table 4']._element)
    cnt = collections.Counter(it[2] for it in its)
    srcs = sorted({f"{HTMMAP[it[4]]}/{it[4].replace('.htm','')}" for it in its if it[4]})
    foot = ('판정: OOTB = 매뉴얼로 확인된 표준 기능(이미지 수록) / Partial = 표준 기능 + 보완 개발 / Gap = 표준 기능 없음 → 요구사항 기술. 근거: CATIA R2026x User Assistance (D:\\Program\\Korean).\n'
            f'집계: OOTB {cnt["OOTB"]} / Partial {cnt["Partial"]} / Gap {cnt["Gap"]}  —  판정은 매뉴얼 기준 Derived (R&D 확인 필요).\n'
            f'Req: HWO "{pdf}"' + ('' if pdf not in ('-', '(없음 / none)') else ' — 요구사항 문서 없음 (Assumption)'))
    set_runs_text(shp['TextBox 5']._element.txBody, foot)
    shp['TextBox 5'].top = Inches(4.62)
    # --- step slides
    new = [fs]
    for s in steps:
        i = int(s['Step'])
        ss = clone_slide(prs, S_STEP, S_STEP.slide_layout.name)
        keep = []
        for sh in list(ss.shapes):
            if sh.is_placeholder: set_runs_text(sh._element.txBody, title, size=(11 if len(title) > 80 else 15 if len(title) > 66 else None)); continue
            if sh.has_table or sh.shape_type == 6: keep.append(sh); continue
            ss.shapes._spTree.remove(sh._element)
        tbl = [k for k in keep if k.has_table][0].table
        grp = [k for k in keep if k.shape_type == 6][0]
        sit = [(k, it) for k, it in enumerate(its) if it[0] == i]
        stats = {it[2] for _, it in sit}
        cat = 'Gap → 개발' if 'Gap' in stats else 'Partial + 개발' if 'Partial' in stats else 'OOTB' if stats else '-'
        cell_text(tbl, 0, 1, trunc(f"{i}. {s['Step 명 (KR)']}", 40)); cell_text(tbl, 0, 3, cat)
        cell_text(tbl, 1, 1, s['Step 설명 (KR)']); cell_text(tbl, 1, 3, trunc(s['Role (KR)'], 24))
        app = str(s['APP (Estimate)'])
        for a, b in [('Custom App (3DEXPERIENCE Platform 기반 개발)', 'Custom App'), ('3DEXPERIENCE Platform AI (Custom)', 'Platform AI (Custom)'),
                     ('3DEXPERIENCE Platform (Collaboration/Change)', 'Platform (Change)'), ('Drafting (Marine Drafting)', 'Drafting'),
                     ('Piping & Instrumentation Diagrams', 'P&ID Diagram'), ('Piping & Tubing 3D Design', 'Piping 3D'), ('3DEXPERIENCE ', '3DX ')]:
            app = app.replace(a, b)
        cell_text(tbl, 2, 3, trunc(app, 20))
        g = {c.name: c for c in grp.shapes}
        std = [it[3] for _, it in sit if it[2] != 'Gap']
        devs = [it[6] for _, it in sit if it[2] != 'OOTB' and it[6]]
        desc = []
        if std: desc += ['[CATIA 표준]'] + [f'{n+1}. {trunc(t, 30)}' for n, t in enumerate(std)]
        if devs: desc += ['[개발 필요]'] + [f'{n+1+len(std)}. {trunc(t, 30)}' for n, t in enumerate(devs)]
        if not desc: desc = ['[Flow Step]', trunc(s['Step 설명 (KR)'], 60)]
        set_runs_text(g['직사각형 5']._element.txBody, '\n'.join(desc))
        gaps = [it[1] for _, it in sit if it[2] == 'Gap']
        set_runs_text(g['직사각형 8']._element.txBody,
                      f"Gap: {', '.join(gaps) if gaps else '-'}\nIssue: -\nDiscussion: {'R&D 개발 범위 협의' if devs else '-'}")
        if sit:
            for (k, it), (x, y, w, h) in zip(sit, grid(len(sit))):
                card(ss, x, y, w, h, uid, k, it)
            srcl = '; '.join(sorted({f"{HTMMAP[it[4]]}/{it[4].replace('.htm','')}" for _, it in sit if it[4]})) or '-'
            pages = ', '.join(sorted({it[7] for _, it in sit}))
            footer = f'Source: {srcl}  |  Req: HWO "{pdf}" {pages}'
        else:
            flow_card(ss, 0.47, 1.60, 6.72, 3.30, s)
            footer = f'Source: -  |  Req: HWO "{pdf}"'
        textbox(ss, 0.45, 4.93, 6.76, 0.22, trunc(footer, 175), 5.5, '7F7F7F')
        new.append(ss)
    # --- order: cover, flow, fitgap, steps, P&O ; drop sample step slide (index 2)
    delete_slide(prs, 2)
    for k, s in enumerate(new): move_slide(prs, s, 2 + k)
    prs.core_properties.title = f'StoryBoard OUT-{no:03d} {name}'
    fn2 = fn1.replace('_V1.pptx', '_V2.pptx')
    prs.save(os.path.join(OUT, fn2))
    report.append(dict(uc=uid, file=fn2, slides=len(prs.slides), n_items=len(its), cnt=dict(cnt), steps=len(steps)))

if __name__ == '__main__':
    import sys
    targets = sys.argv[1:] or list(items.I)
    for u in targets: build(u)
    json.dump(report, open('/home/claude/report_pip.json', 'w'), ensure_ascii=False, indent=1)
    for r in report: print(r)
