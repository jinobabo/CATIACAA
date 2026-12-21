import copy, re, os, json, collections
from pptx import Presentation
from openpyxl import load_workbook
from PIL import ImageFont
from lxml import etree

A = '{http://schemas.openxmlformats.org/drawingml/2006/main}'
EMU = 914400
SRC = '/mnt/user-data/uploads/Claude/OUTPUT/HWO_Outfitting_UseCase_Specification_ER_Remaining88_v1_KR_EN.xlsx'
TPL = '/mnt/user-data/uploads/Claude/OUTPUT/STORYBOARD_v2/HWO_VC_D6.01_StoryBoard_Outfitting_OUT-184_Illumination Calculation_V1.pptx'
OUT = '/mnt/user-data/outputs/STORYBOARD_ER88'
os.makedirs(OUT, exist_ok=True)

CJK = ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc', 100, index=1)  # KR
LAT = ImageFont.truetype('/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf', 100)
LATB = ImageFont.truetype('/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf', 100)
CJKB = ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc', 100, index=1)

def tw(s, pt, bold=False):
    w = 0
    for ch in s:
        f = (CJKB if bold else CJK) if ord(ch) > 0x2E80 else (LATB if bold else LAT)
        w += f.getlength(ch)
    return w / 100 * pt / 72 * 1.06

def nlines(text, pt, width, bold=False):
    lines, cur = 1, ''
    for word in text.split(' '):
        cand = (cur + ' ' + word) if cur else word
        if tw(cand, pt, bold) <= width:
            cur = cand; continue
        if cur:
            lines += 1
        cur = word
        while tw(cur, pt, bold) > width:  # hard break long word
            i = len(cur)
            while i > 1 and tw(cur[:i], pt, bold) > width: i -= 1
            cur = cur[i:]; lines += 1
    return lines

def lh(pt): return pt * 1.2 / 72

# ---------- data ----------
wb = load_workbook(SRC, read_only=True)
H = None; ucs = []
for r in wb['UC List'].iter_rows(values_only=True):
    if H is None: H = r; continue
    if r[0]: ucs.append(dict(zip(H, r)))
steps = collections.defaultdict(list)
SH = None
for r in wb['Step'].iter_rows(values_only=True):
    if SH is None: SH = r; continue
    if r[0]: steps[r[0]].append(dict(zip(SH, r)))
spec = {}; cur = None
for a, b in wb['UC 명세_KR'].iter_rows(values_only=True):
    if a and re.match(r'^OUT-\d+\s', str(a)):
        cur = str(a).split()[0]; spec[cur] = {}
    elif cur and a and b: spec[cur][a] = b

TEAM = {'배관': '배관', '철의장': '철의장', '선실': '선실', '전장': '전장', '공통': '의장'}

def trunc(s, n):
    s = str(s).strip()
    return s if len(s) <= n else s[:n - 1] + '…'

def safe_name(s):
    s = re.sub(r'[\\/:*?"<>|]', '', s).strip()
    s = re.sub(r'\s+', ' ', s)
    return s[:40].rstrip()

# ---------- pptx helpers ----------
def set_text(txBody, text):
    ps = txBody.findall(A + 'p')
    for p in ps[1:]: txBody.remove(p)
    p = ps[0]
    runs = p.findall(A + 'r')
    for el in list(p):
        if el.tag in (A + 'br', A + 'fld') or (el.tag == A + 'r' and el is not runs[0]):
            p.remove(el)
    r = runs[0]
    r.find(A + 'rPr').attrib.pop('err', None)
    r.find(A + 't').text = text
    return r

def set_size(txBody, pt):
    for rpr in txBody.iter(A + 'rPr'): rpr.set('sz', str(int(round(pt * 100))))

def xfrm(el, x, y, w, h):
    off = el.find('.//' + A + 'off'); ext = el.find('.//' + A + 'ext')
    off.set('x', str(int(x * EMU))); off.set('y', str(int(y * EMU)))
    ext.set('cx', str(int(w * EMU))); ext.set('cy', str(int(h * EMU)))

def slots(n):
    if n == 3: return [(1.11, 2.19), (4.75, 2.19), (7.25, 3.81)], 1.9
    if n == 4: return [(1.11, 2.19), (4.75, 2.19), (7.25, 3.81), (3.2, 3.81)], 1.9
    if 5 <= n <= 7:
        pts = [(x, 2.19) for x in [1.11, 2.93, 4.75, 6.93]] + [(x, 3.81) for x in [7.25, 5.25, 3.2]]
        return pts[:n], 1.7
    if n == 8:
        return [(1.11 + i * 1.55, 2.19) for i in range(5)] + [(x, 3.81) for x in [7.25, 5.25, 3.2]], 1.5
    raise ValueError(f'no slot rule for n={n}')

report = []

def build(uc):
    uid = uc['UC ID']; no = int(uc['NO']); name = str(uc['Task Name (EN)']).strip()
    st = sorted(steps[uid], key=lambda s: int(s['Step']))
    sp = spec[uid]
    prs = Presentation(TPL)
    # cover
    t = prs.slides[0].shapes[1]._element.txBody
    runs = t.findall('.//' + A + 'r')
    runs[1].find(A + 't').text = f'{no}.OUTFITTING-OUT-{no:03d}'
    runs[2].find(A + 't').text = name
    if len(name) > 42:
        sz = '1800' if len(name) > 50 else '2000'
        for rpr in runs[2:3]: rpr.find(A + 'rPr').set('sz', sz)
        for br in t.findall('.//' + A + 'br'): pass
        br2 = t.findall('.//' + A + 'br')[-1].find(A + 'rPr'); br2.set('sz', sz)
    # flow slide
    s2 = prs.slides[1]; tree = s2.shapes._spTree
    byname = {sh.name: sh for sh in s2.shapes}
    set_text(byname['제목 4']._element.txBody, f'USE CASE : {no}.{name}')
    T_oval = copy.deepcopy(byname['Oval 1']._element)
    T_lab = copy.deepcopy(byname['Label 1']._element)
    T_desc = copy.deepcopy(byname['Desc 1']._element)
    alt = byname['Rounded Rectangle 26']._element
    for sh in list(s2.shapes):
        if sh.name not in ('제목 4', 'Rounded Rectangle 26'):
            tree.remove(sh._element)
    # alt box
    alt_txt = 'Alt/Exception: ' + str(sp.get('대안/예외 (Alt/Exception)', '-')).replace('\n', ' ')
    set_text(alt.txBody, alt_txt)
    al = nlines(alt_txt, 8, 9.4 - 0.1)
    ah = max(0.28, al * 0.135 + 0.08)
    xfrm(alt, 0.3, 5.58 - ah, 9.4, ah)
    alt_top = 5.58 - ah
    pos, w = slots(len(st))
    sid = 101; issues = []
    for i, (s, (x, y)) in enumerate(zip(st, pos), 1):
        label = trunc(s['Step 명 (KR)'], 27); desc = str(s['Step 설명 (KR)']).strip()
        cx = x + 0.195; bx = cx - w / 2; inner = w - 0.02
        ll = nlines(label, 10, inner, True); lab_h = ll * lh(10)
        top = y < 3
        for pt in [8.5, 8, 7.5, 7]:
            dl = nlines(desc, pt, inner); dh = dl * lh(pt)
            if top:
                d_top = min(1.48, 2.10 - dh) if dh < 0.62 else 2.10 - dh
                l_top = d_top - 0.03 - lab_h
                ok = l_top >= 0.72
            else:
                l_top = 4.27; d_top = 4.27 + lab_h + 0.03
                ok = d_top + dh <= alt_top - 0.04
            if ok: break
        if not ok: issues.append(f'step{i} overflow')
        o = copy.deepcopy(T_oval); lb = copy.deepcopy(T_lab); de = copy.deepcopy(T_desc)
        for el, nm in ((o, f'Oval {i}'), (lb, f'Label {i}'), (de, f'Desc {i}')):
            c = el.find('.//{http://schemas.openxmlformats.org/presentationml/2006/main}cNvPr')
            c.set('id', str(sid)); c.set('name', nm); sid += 1
        set_text(o.txBody, str(i)); xfrm(o, x, y, 0.39, 0.39)
        set_text(lb.txBody, label); xfrm(lb, bx, l_top, w, lab_h)
        lb.txBody.find(A + 'bodyPr').set('anchor', 'b' if top else 't')
        set_text(de.txBody, desc); set_size(de.txBody, pt); xfrm(de, bx, d_top, w, dh)
        tree.append(o); tree.append(lb); tree.append(de)
    tree.remove(alt); tree.append(alt)
    # sample step slide title
    for sh in prs.slides[2].shapes:
        if sh.name == '제목 4': set_text(sh._element.txBody, f'USE CASE : {no}. {name}')
    # P&O
    trade = uc['공종 (KR)']; team = TEAM.get(trade, trade)
    actors = re.split(r'[,，/]', str(uc['Actor (KR)']))
    a1 = re.sub(r'\(.*?\)', '', actors[0]).strip()
    a2 = re.sub(r'\(.*?\)', '', actors[1]).strip() if len(actors) > 1 else 'PLM 관리자'
    resp = trunc(str(sp.get('설명 (Description)', name)), 18)
    t1 = [['DS Role', 'Business Role', 'Business Organization', 'Remarks'],
          ['Design Engineer', a1, f'{team}설계팀', 'Derived'],
          ['Data/Lib. Manager', a2, 'PLM/Data 관리팀', 'Derived'],
          ['QA Reviewer', 'QA Reviewer', 'QA Team', 'Estimate']]
    t2 = [['Collaborative Space', 'Business Organization', 'Responsibility', 'Remarks'],
          [f'{team} Design', f'{team}설계팀', resp, 'Derived'],
          [f'{team} Eng. Std.', f'{team}Eng.팀', 'Rule/Spec 유지보수', 'Estimate'],
          ['QA / Configuration', 'QA Team', '품질 검증/승인', 'Estimate']]
    tbls = [sh for sh in prs.slides[3].shapes if sh.has_table]
    tbls.sort(key=lambda s: s.top)
    for sh, data in zip(tbls, (t1, t2)):
        for r, row in enumerate(data):
            for c, v in enumerate(row):
                set_text(sh.table.cell(r, c)._tc.txBody, v)
    prs.core_properties.title = f'StoryBoard OUT-{no:03d} {name}'
    fn = f'HWO_VC_D6.01_StoryBoard_Outfitting_OUT-{no:03d}_{safe_name(name)}_V1.pptx'
    prs.save(os.path.join(OUT, fn))
    report.append(dict(uc=uid, n=len(st), file=fn, issues=issues, trade=trade))

for uc in ucs:
    build(uc)
json.dump(report, open('/home/claude/report.json', 'w'), ensure_ascii=False, indent=1)
print(len(report), [r for r in report if r['issues']])
