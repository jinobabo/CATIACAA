import copy, os, re, json, math, collections
from pptx import Presentation
from pptx.util import Inches, Pt, Emu
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from PIL import Image, ImageFont
A = '{http://schemas.openxmlformats.org/drawingml/2006/main}'
P = '{http://schemas.openxmlformats.org/presentationml/2006/main}'
R = '{http://schemas.openxmlformats.org/officeDocument/2006/relationships}'
IMGBASE = '/mnt/user-data/uploads/Korean/'
os.makedirs('/home/claude/imgcache', exist_ok=True)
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

