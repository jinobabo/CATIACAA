# HWO 비-ER 169건 StoryBoard V2 builder (spec/<NO>.json 기반)
# V1(snake flow) 은 임시 생성만 하고, V2 (Fit/Gap + Step 카드) 만 산출
# Gap 카드: HWO 요구사항 PDF 해당 페이지 이미지 + 요구 내용
import sys, subprocess, glob
sys.path.insert(0, '/home/claude')
from helpers169 import *
from PIL import ImageFont as IF

# 원 V1 템플릿(STORYBOARD_v2)이 현재 장치에 없어, 동일 템플릿으로 생성된 ER88 V1 deck 을 기반으로 사용
TPL = '/mnt/user-data/uploads/Claude/OUTPUT/STORYBOARD_ER88/HWO_VC_D6.01_StoryBoard_Outfitting_OUT-007_DUCT Auto Routing & Pressure Loss Check_V1.pptx'
V4 = '/mnt/user-data/uploads/Claude/OUTPUT/STORYBOARD_STEP/HWO_VC_D6.01_StoryBoard_Outfitting_OUT-184_Illumination Calculation_V4.pptx'
REQD = '/mnt/user-data/uploads/Claude/의장/SIL/Req from HWO/의장/'
OUT = '/mnt/user-data/outputs/STORYBOARD_169'
TMP = '/home/claude/v1tmp'
os.makedirs(OUT, exist_ok=True); os.makedirs(TMP, exist_ok=True); os.makedirs('/home/claude/reqcrop', exist_ok=True)
import pdfmap, items_pip
CAT = {d['id']: d for d in json.load(open('/home/claude/catalog.json'))}
HTMMAP = json.load(open('/mnt/user-data/uploads/Claude/OUTPUT/STORYBOARD_ER88/_build/htmmap.json')); HTMMAP.update(items_pip.HTM)
for l in open('/home/claude/alltopics.txt'):
    p = l.rstrip('\n').split('\t')
    if len(p) == 3: HTMMAP.setdefault(p[2], p[0])
REQ = {r[0]: r for r in json.load(open('/home/claude/req279.json'))}
def trade(g):
    for k, v in [('배관', '배관'), ('전장', '전장'), ('공통', '공통'), ('선실', '선실'), ('철의', '철의장')]:
        if g.startswith(k): return v
TEAM = {'배관': '배관', '철의장': '철의장', '선실': '선실', '전장': '전장', '공통': '의장'}

# ---------- V1 (flow) : build_sb logic ----------
CJKr = IF.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc', 100, index=1)
CJKb = IF.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc', 100, index=1)
LATr = IF.truetype('/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf', 100)
LATb = IF.truetype('/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf', 100)
def tw1(s, pt, bold=False):
    return sum(((CJKb if bold else CJKr) if ord(c) > 0x2E80 else (LATb if bold else LATr)).getlength(c) for c in s) / 100 * pt / 72 * 1.06
def nl1(text, pt, width, bold=False):
    lines, cur = 1, ''
    for word in text.split(' '):
        cand = (cur + ' ' + word) if cur else word
        if tw1(cand, pt, bold) <= width: cur = cand; continue
        if cur: lines += 1
        cur = word
        while tw1(cur, pt, bold) > width:
            i = len(cur)
            while i > 1 and tw1(cur[:i], pt, bold) > width: i -= 1
            cur = cur[i:]; lines += 1
    return lines
def lh(pt): return pt * 1.2 / 72
def set_text(txBody, text):
    ps = txBody.findall(A + 'p')
    for p in ps[1:]: txBody.remove(p)
    p = ps[0]; runs = p.findall(A + 'r')
    for el in list(p):
        if el.tag in (A + 'br', A + 'fld') or (el.tag == A + 'r' and el is not runs[0]): p.remove(el)
    r = runs[0]; r.find(A + 'rPr').attrib.pop('err', None); r.find(A + 't').text = text
def set_size(txBody, pt):
    for rpr in txBody.iter(A + 'rPr'): rpr.set('sz', str(int(round(pt * 100))))
EMU = 914400
def xfrm(el, x, y, w, h):
    off = el.find('.//' + A + 'off'); ext = el.find('.//' + A + 'ext')
    off.set('x', str(int(x * EMU))); off.set('y', str(int(y * EMU))); ext.set('cx', str(int(w * EMU))); ext.set('cy', str(int(h * EMU)))
def slots(n):
    if n == 3: return [(1.11, 2.19), (4.75, 2.19), (7.25, 3.81)], 1.9
    if n == 4: return [(1.11, 2.19), (4.75, 2.19), (7.25, 3.81), (3.2, 3.81)], 1.9
    if 5 <= n <= 7:
        pts = [(x, 2.19) for x in [1.11, 2.93, 4.75, 6.93]] + [(x, 3.81) for x in [7.25, 5.25, 3.2]]
        return pts[:n], 1.7
    return [(1.11 + i * 1.55, 2.19) for i in range(5)] + [(x, 3.81) for x in [7.25, 5.25, 3.2]], 1.5

def build_v1(no, name, sp, tr, path):
    prs = Presentation(TPL)
    t = prs.slides[0].shapes[1]._element.txBody
    runs = t.findall('.//' + A + 'r')
    runs[1].find(A + 't').text = f'{no}.OUTFITTING-OUT-{no:03d}'; runs[2].find(A + 't').text = name
    if len(name) > 42:
        sz = '1800' if len(name) > 50 else '2000'
        runs[2].find(A + 'rPr').set('sz', sz); t.findall('.//' + A + 'br')[-1].find(A + 'rPr').set('sz', sz)
    s2 = prs.slides[1]; tree = s2.shapes._spTree; byname = {sh.name: sh for sh in s2.shapes}
    set_text(byname['제목 4']._element.txBody, f'USE CASE : {no}.{name}')
    T_oval = copy.deepcopy(byname['Oval 1']._element); T_lab = copy.deepcopy(byname['Label 1']._element); T_desc = copy.deepcopy(byname['Desc 1']._element)
    alt = byname['Rounded Rectangle 26']._element
    for sh in list(s2.shapes):
        if sh.name not in ('제목 4', 'Rounded Rectangle 26'): tree.remove(sh._element)
    alt_txt = 'Alt/Exception: ' + sp['alt'].replace('\n', ' ')
    set_text(alt.txBody, alt_txt)
    ah = max(0.28, nl1(alt_txt, 8, 9.3) * 0.135 + 0.08); xfrm(alt, 0.3, 5.58 - ah, 9.4, ah); alt_top = 5.58 - ah
    st = sp['steps']; pos, w = slots(len(st)); sid = 101; issues = []
    for i, (s, (x, y)) in enumerate(zip(st, pos), 1):
        label = trunc(s['name'], 27); desc = s['desc'].strip()
        cx = x + 0.195; bx = cx - w / 2; inner = w - 0.02
        lab_h = nl1(label, 10, inner, True) * lh(10); top = y < 3
        for pt in [8.5, 8, 7.5, 7]:
            dh = nl1(desc, pt, inner) * lh(pt)
            if top:
                d_top = min(1.48, 2.10 - dh) if dh < 0.62 else 2.10 - dh; l_top = d_top - 0.03 - lab_h; ok = l_top >= 0.72
            else:
                l_top = 4.27; d_top = 4.27 + lab_h + 0.03; ok = d_top + dh <= alt_top - 0.04
            if ok: break
        if not ok: issues.append(f'flow step{i} overflow')
        o = copy.deepcopy(T_oval); lb = copy.deepcopy(T_lab); de = copy.deepcopy(T_desc)
        for el, nm in ((o, f'Oval {i}'), (lb, f'Label {i}'), (de, f'Desc {i}')):
            c = el.find('.//' + P + 'cNvPr'); c.set('id', str(sid)); c.set('name', nm); sid += 1
        set_text(o.txBody, str(i)); xfrm(o, x, y, 0.39, 0.39)
        set_text(lb.txBody, label); xfrm(lb, bx, l_top, w, lab_h); lb.txBody.find(A + 'bodyPr').set('anchor', 'b' if top else 't')
        set_text(de.txBody, desc); set_size(de.txBody, pt); xfrm(de, bx, d_top, w, dh)
        tree.append(o); tree.append(lb); tree.append(de)
    tree.remove(alt); tree.append(alt)
    team = TEAM[tr]
    actors = re.split(r'[,，/]', sp['actor'])
    a1 = re.sub(r'\(.*?\)', '', actors[0]).strip(); a2 = re.sub(r'\(.*?\)', '', actors[1]).strip() if len(actors) > 1 else 'PLM 관리자'
    resp = trunc(REQ[no][4], 18)
    t1 = [['DS Role', 'Business Role', 'Business Organization', 'Remarks'], ['Design Engineer', a1, f'{team}설계팀', 'Derived'],
          ['Data/Lib. Manager', a2, 'PLM/Data 관리팀', 'Derived'], ['QA Reviewer', 'QA Reviewer', 'QA Team', 'Estimate']]
    t2 = [['Collaborative Space', 'Business Organization', 'Responsibility', 'Remarks'], [f'{team} Design', f'{team}설계팀', resp, 'Derived'],
          [f'{team} Eng. Std.', f'{team}Eng.팀', 'Rule/Spec 유지보수', 'Estimate'], ['QA / Configuration', 'QA Team', '품질 검증/승인', 'Estimate']]
    tbls = sorted([sh for sh in prs.slides[3].shapes if sh.has_table], key=lambda s: s.top)
    for sh, data in zip(tbls, (t1, t2)):
        for r, row in enumerate(data):
            for c, v in enumerate(row): set_text(sh.table.cell(r, c)._tc.txBody, v)
    prs.save(path)
    return issues

# ---------- requirement page image ----------
def req_page(no, page):
    if no not in pdfmap.PDF or not page: return None
    out = f'/home/claude/reqcrop/{no}-{page}.png'
    if os.path.exists(out): return out
    cands = glob.glob(f'/home/claude/reqpng/{no}-*.png')
    src = None
    for c in cands:
        if int(c.rsplit('-', 1)[1][:-4]) == int(page): src = c
    if not src:
        pref = f'/tmp/claude-0/rp_{no}_{page}'
        subprocess.run(['pdftoppm', '-r', '80', '-png', '-f', str(page), '-l', str(page), '-singlefile', REQD + pdfmap.PDF[no], pref], check=False)
        src = pref + '.png' if os.path.exists(pref + '.png') else None
    if not src: return None
    im = Image.open(src).convert('RGB'); W, H = im.size
    im = im.crop((0, int(H * 0.045), W, int(H * 0.945)))
    im.save(out); return out

# ---------- cards ----------
def card(slide, x, y, w, h, no, it, gtxt):
    st = it['status']
    rect(slide, x, y, w, h, 'FFFFFF', 'BFBFBF'); rect(slide, x, y, w, 0.24, 'E6EEF6')
    textbox(slide, x + 0.02, y + 0.01, w - 0.72, 0.22, trunc(it['name'], int((w - 0.75) * 15)), 7.5, '005386', True, 'm')
    b = rect(slide, x + w - 0.68, y + 0.04, 0.64, 0.16, COL[st], shape=MSO_SHAPE.ROUNDED_RECTANGLE)
    tf = b.text_frame; tf.margin_left = tf.margin_right = tf.margin_top = tf.margin_bottom = 0; tf.vertical_anchor = MSO_ANCHOR.MIDDLE
    p = tf.paragraphs[0]; p.alignment = PP_ALIGN.CENTER; r = p.add_run(); r.text = BADGE[st]
    r.font.size = Pt(6.5); r.font.bold = True; r.font.name = FONT; r.font.color.rgb = RGBColor.from_string('FFFFFF')
    bx, by, bw, bh = x + 0.04, y + 0.27, w - 0.08, h - 0.30
    sz = 6.5 if w < 3 else 7
    if st == 'Gap':
        img = req_page(no, it.get('page'))
        lines = [[('■ HWO 요구사항: ', 'C00000', True), (gtxt or it['req'], '262626', False)],
                 [('■ 개발 필요: ', 'C00000', True), (it['dev'], 'C00000', False)]]
        th = 0.13 * sum(nlines(''.join(t for t, _, _ in l), sz, bw - 0.06) for l in lines) * sz / 6.5 + 0.04
        if img and bh - th - 0.2 > 0.45:
            textbox(slide, bx, by, bw, th, '', sz, runs=lines)
            add_image(slide, img, bx, by + th + 0.02, bw, bh - th - 0.22)
            textbox(slide, bx, y + h - 0.20, bw, 0.18, f'HWO 요구사항 문서 p.{it["page"]} (CATIA 표준 기능 없음)', 5.5, '7F7F7F', align=PP_ALIGN.CENTER)
            return 'img'
        lines.insert(1, [('■ CATIA 현황: ', 'C00000', True), ('표준 기능 없음', '262626', False)])
        if not img: lines.append([('※ 요구사항 PDF 그림 없음 (과제 설명 기준, Assumption)' if no not in pdfmap.PDF else '※ 카드 공간 부족으로 PDF 그림 생략 (Req 문서 참조)', '7F7F7F', False)])
        textbox(slide, bx, by, bw, bh, '', sz, runs=lines)
        return 'txt'
    c = CAT.get(it.get('fid')) if it.get('fid') else None
    if c and c['img'] and os.path.exists(IMGBASE + c['img']):
        lines = [[('■ CATIA 표준: ', '262626', True), (it['func'], '262626', False)]]
        if st == 'Partial': lines.append([('■ 개발 필요: ', 'C00000', True), (it['dev'], 'C00000', False)])
        th = 0.13 * sum(nlines(''.join(t for t, _, _ in l), 6.5, bw - 0.06) for l in lines) + 0.04
        textbox(slide, bx, by, bw, th, '', 6.5, runs=lines)
        add_image(slide, img_file(c['img']), bx, by + th + 0.02, bw, bh - th - 0.22)
        textbox(slide, bx, y + h - 0.20, bw, 0.18, c['cap'] + ' (매뉴얼 그림)', 5.5, '7F7F7F', align=PP_ALIGN.CENTER)
        return 'man'
    paras = [[('■ CATIA 표준', COL[st], True)], [('- ' + it['func'], '262626', False)], [('■ 요구사항', COL[st], True)], [('- ' + it['req'], '262626', False)]]
    if st == 'Partial': paras += [[('■ 개발 필요', 'C00000', True)], [('- ' + it['dev'], 'C00000', False)]]
    paras += [[('※ 매뉴얼 본문 기준 판정 (화면 그림 미수록)', '7F7F7F', False)]]
    textbox(slide, bx, by, bw, bh, '', 7.5 if w > 4 else 6.5, runs=paras)
    return 'txt'

def htm_of(it):
    if it.get('fid') and it['fid'] in CAT: return CAT[it['fid']]['htm']
    return it.get('htm')

def flow_card(slide, x, y, w, h, s):
    rect(slide, x, y, w, h, 'FFFFFF', 'BFBFBF'); rect(slide, x, y, w, 0.24, 'E6EEF6')
    textbox(slide, x + 0.02, y + 0.01, w - 0.1, 0.22, s['name'], 7.5, '005386', True, 'm')
    textbox(slide, x + 0.04, y + 0.27, w - 0.08, h - 0.3, '', 7.5, runs=[[('■ Step 설명', '005386', True)], [('- ' + s['desc'], '262626', False)],
            [('■ 비고', '005386', True)], [('- 이 Step 에 매핑된 별도 Fit/Gap 항목 없음 (Flow 연결 Step)', '262626', False)]])

src = Presentation(V4); S_FIT, S_STEP = src.slides[2], src.slides[4]
report = []

def build(no):
    sp = json.load(open(f'/home/claude/spec/{no}.json'))
    row = REQ[no]; tr = trade(row[2]); name = str(row[6]).strip()
    fn1 = f'HWO_VC_D6.01_StoryBoard_Outfitting_OUT-{no:03d}_{safe_name(name)}_V1.pptx'
    p1 = os.path.join(TMP, fn1)
    issues = build_v1(no, name, sp, tr, p1)
    prs = Presentation(p1)
    its = sp['items']; steps = sp['steps']; gt = sp.get('gap_text', {})
    pdf = pdfmap.PDF.get(no, '-').replace('.pdf', '') if no in pdfmap.PDF else '-'
    title = f'USE CASE : {no}. {name}'
    tsz = 11 if len(title) > 80 else 15 if len(title) > 66 else None
    fs = clone_slide(prs, S_FIT, S_FIT.slide_layout.name); shp = {s.name: s for s in fs.shapes}
    for s in fs.shapes:
        if s.is_placeholder: set_runs_text(s._element.txBody, title, size=tsz)
    rowsd = [[(str(i + 1), '262626', False), (trunc(it['name'], 30), '262626', False), (trunc(it['func'], 34), '262626', False), (BADGE[it['status']], COL[it['status']], True)] for i, it in enumerate(its)]
    half = math.ceil(len(rowsd) / 2)
    fill_table(shp['Table 3'], rowsd[:half])
    if rowsd[half:]: fill_table(shp['Table 4'], rowsd[half:])
    else: fs.shapes._spTree.remove(shp['Table 4']._element)
    cnt = collections.Counter(it['status'] for it in its)
    foot = ('판정: OOTB = 매뉴얼로 확인된 표준 기능 / Partial = 표준 기능 + 보완 개발 / Gap = 표준 기능 없음 → HWO 요구사항(문서 그림·내용) 기술. 근거: CATIA R2026x User Assistance (D:\\Program\\Korean).\n'
            f'집계: OOTB {cnt["OOTB"]} / Partial {cnt["Partial"]} / Gap {cnt["Gap"]}  —  판정은 매뉴얼 기준 Derived (R&D 확인 필요).\n'
            f'Req: HWO "{pdf}"' + ('' if pdf != '-' else ' — 요구사항 PDF 없음, 과제 설명 기준 (Assumption)'))
    set_runs_text(shp['TextBox 5']._element.txBody, foot); shp['TextBox 5'].top = Inches(4.62)
    new = [fs]; kinds = collections.Counter()
    for i, s in enumerate(steps, 1):
        ss = clone_slide(prs, S_STEP, S_STEP.slide_layout.name); keep = []
        for sh in list(ss.shapes):
            if sh.is_placeholder: set_runs_text(sh._element.txBody, title, size=tsz); continue
            if sh.has_table or sh.shape_type == 6: keep.append(sh); continue
            ss.shapes._spTree.remove(sh._element)
        tbl = [k for k in keep if k.has_table][0].table; grp = [k for k in keep if k.shape_type == 6][0]
        sit = [(k, it) for k, it in enumerate(its) if it['step'] == i]
        stats = {it['status'] for _, it in sit}
        cat = 'Gap → 개발' if 'Gap' in stats else 'Partial + 개발' if 'Partial' in stats else 'OOTB' if stats else '-'
        cell_text(tbl, 0, 1, trunc(f"{i}. {s['name']}", 40)); cell_text(tbl, 0, 3, cat)
        cell_text(tbl, 1, 1, s['desc']); cell_text(tbl, 1, 3, trunc(s['role'], 24)); cell_text(tbl, 2, 3, trunc(s['app'], 20))
        g = {c.name: c for c in grp.shapes}
        std = [it['func'] for _, it in sit if it['status'] != 'Gap']; devs = [it['dev'] for _, it in sit if it['status'] != 'OOTB' and it['dev']]
        desc = []
        if std: desc += ['[CATIA 표준]'] + [f'{n+1}. {trunc(t, 30)}' for n, t in enumerate(std)]
        if devs: desc += ['[개발 필요]'] + [f'{n+1+len(std)}. {trunc(t, 30)}' for n, t in enumerate(devs)]
        if not desc: desc = ['[Flow Step]', trunc(s['desc'], 60)]
        set_runs_text(g['직사각형 5']._element.txBody, '\n'.join(desc))
        gaps = [it['name'] for _, it in sit if it['status'] == 'Gap']
        set_runs_text(g['직사각형 8']._element.txBody, f"Gap: {trunc(', '.join(gaps), 60) if gaps else '-'}\nIssue: -\nDiscussion: {'R&D 개발 범위 협의' if devs else '-'}")
        if sit:
            for (k, it), (x, y, w, h) in zip(sit, grid(len(sit))):
                kinds[card(ss, x, y, w, h, no, it, gt.get(str(k)))] += 1
            srcl = '; '.join(sorted({f"{HTMMAP.get(htm_of(it), '?')}/{htm_of(it).replace('.htm', '')}" for _, it in sit if htm_of(it)})) or '-'
            pages = ', '.join(sorted({f"p.{it['page']}" for _, it in sit if it.get('page')}))
            footer = f'Source: {srcl}  |  Req: HWO "{pdf}" {pages}'
        else:
            flow_card(ss, 0.47, 1.60, 6.72, 3.30, s); footer = f'Source: -  |  Req: HWO "{pdf}"'
        textbox(ss, 0.45, 4.93, 6.76, 0.22, trunc(footer, 175), 5.5, '7F7F7F')
        new.append(ss)
    delete_slide(prs, 2)
    for k, s in enumerate(new): move_slide(prs, s, 2 + k)
    prs.core_properties.title = f'StoryBoard OUT-{no:03d} {name}'
    fn2 = fn1.replace('_V1.pptx', '_V2.pptx'); d = os.path.join(OUT, tr); os.makedirs(d, exist_ok=True)
    prs.save(os.path.join(d, fn2))
    report.append(dict(no=no, trade=tr, file=fn2, slides=len(prs.slides), n_items=len(its), cnt=dict(cnt), kinds=dict(kinds), steps=len(steps), issues=issues, pdf=pdf))

if __name__ == '__main__':
    targets = [int(a) for a in sys.argv[1:]] or sorted(int(f[:-5]) for f in os.listdir('/home/claude/spec'))
    for n in targets:
        try: build(n)
        except Exception as e:
            import traceback; traceback.print_exc(); report.append(dict(no=n, error=str(e)))
    json.dump(report, open('/home/claude/report169.json', 'w'), ensure_ascii=False, indent=1)
    print(len(report), [r for r in report if r.get('error') or r.get('issues')])
