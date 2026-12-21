"""선실 StoryBoard V2 -> V3 : Step 화면을 HWO_Accommodation_Integrated_Demo_v02_CATIA-UI 캡처로 교체
usage: python3 build_v3.py  (inputs: staged V2 pptx, shot/img/*.png, shot/specs.json)"""
import glob, re, os, json, copy
from pptx import Presentation
from pptx.util import Emu, Pt
from pptx.dml.color import RGBColor
from PIL import Image

SRC = '/mnt/user-data/uploads/Claude/OUTPUT/STORYBOARD_ER88/선실'
IMG = '/home/claude/acc/shot/img'
OUT = '/home/claude/acc/out'
SPEC = json.load(open('/home/claude/acc/shot/specs.json', encoding='utf-8'))
DEMO = 'HWO_Accommodation_Integrated_Demo_v02_CATIA-UI'
os.makedirs(OUT, exist_ok=True); os.makedirs(OUT + '/jpg', exist_ok=True)

# Steps area of the step slide (EMU)
AX0, AX1, AY0, AY1 = 429768, 6574536, 1463040, 4480560
LW = 3794760                     # left column (screen) width
GAP = 64008
RX = AX0 + LW + GAP; RW = AX1 - RX
SH = int(LW * 9 / 16)            # screenshot height

def jpg(path):
    o = OUT + '/jpg/' + os.path.basename(path).replace('.png', '.jpg')
    if not os.path.exists(o):
        im = Image.open(path).convert('RGB'); im = im.resize((1800, int(1800 * im.height / im.width)), Image.LANCZOS)
        im.save(o, quality=88, optimize=True)
    return o

def setpos(sh, x, y, w, h):
    sh.left, sh.top, sh.width, sh.height = int(x), int(y), int(w), int(h)

def text_h(sh, width, scale=1.0):
    """estimate height of a text box at given width"""
    tot = 0
    for p in sh.text_frame.paragraphs:
        sz = None
        for r in p.runs:
            if r.font.size: sz = r.font.size.pt
        sz = (sz or 6.5) * scale
        t = ''.join(r.text for r in p.runs)
        units = sum(1.0 if ord(c) > 0x2E80 else 0.56 for c in t) or 1
        cpl = max(8, (width / 12700 - 10) / sz)
        lines = max(1, -(-units // cpl))
        tot += lines * sz * 1.22
    return int((tot + 6) * 12700)

def scale_font(sh, k):
    for p in sh.text_frame.paragraphs:
        for r in p.runs:
            if r.font.size: r.font.size = Pt(round(r.font.size.pt * k * 2) / 2)

def desc(s):
    v = '3D 모델' if s['view'] == '3d' else '2D 도면' + {'plan': ' (Plan)', 'front': ' (Window Front)', 'side': ' (Visibility Section)', 'mast': ' (Mast 방진검토)'}.get(s['dw'] or '', '')
    side = {'rep': '결과', 'log': '작업 이력', 'fitgap': 'Fit/Gap'}[s['side']]
    st = '실행 결과' if s['run'] else '입력 (실행 전)'
    if s.get('extra') == 'y_back': st = 'Symbol → Wireline 재변환'
    if s.get('extra') == 'spOn': st = '특정 간격 수정 후 재실행'
    o = ' · 벽 투시' if s.get('opt') == 'xray' else ''
    return f"{s['uc']} {st} · {v}{o} · {'Command Dialog · ' if s['dlg'] and s['view']=='3d' else ''}{side} 패널"

def add_text(slide, x, y, w, h, text, size=6, color=(0x5f, 0x6b, 0x77), bold=False):
    tb = slide.shapes.add_textbox(int(x), int(y), int(w), int(h)); tf = tb.text_frame
    tf.margin_left = tf.margin_right = Emu(18288); tf.margin_top = tf.margin_bottom = Emu(0); tf.word_wrap = True
    r = tf.paragraphs[0].add_run(); r.text = text; r.font.size = Pt(size); r.font.bold = bold; r.font.color.rgb = RGBColor(*color)
    return tb

def rebuild(slide, uc, k, spec, log):
    shapes = list(slide.shapes)
    src = [s for s in shapes if s.has_text_frame and s.text_frame.text.startswith('Source:')]
    region = [s for s in shapes if AY0 - 60000 <= s.top < AY1 and s.left < AX1 and s.shape_type != 6 and not s.has_table
              and s not in src and not (s.is_placeholder)]
    # --- group into cards
    cards = []; pics = []; caps = []
    for s in region:
        t = s.text_frame.text.strip() if s.has_text_frame else ''
        if s.shape_type == 13:
            pics.append(s); continue
        if s.shape_type == 1 and not t and s.height > 400000:
            cards.append(dict(frame=s, bar=None, title=None, badge=None, body=[])); continue
        if not cards: cards.append(dict(frame=None, bar=None, title=None, badge=None, body=[]))
        c = cards[-1]
        if s.shape_type == 1 and not t and s.height < 260000: c['bar'] = s
        elif s.shape_type == 1 and t: c['badge'] = s
        elif s.has_text_frame and s.height == 164592 and pics: caps.append((s, pics[-1]))
        elif s.has_text_frame and s.height == 201168 and c['title'] is None: c['title'] = s
        elif s.has_text_frame and s.height == 201168:            # stacked sub-card title
            cards.append(dict(frame=None, bar=None, title=s, badge=None, body=[]))
        elif s.has_text_frame: c['body'].append(s)
        else: c['body'].append(s)
    # remove "no screen" remark paragraphs
    for c in cards:
        for b in c['body']:
            for p in list(b.text_frame.paragraphs):
                if '그림 없음' in p.text or '그림 미수록' in p.text:
                    p._p.getparent().remove(p._p)
    # --- right column: cards
    def layout(scale):
        y = AY0; plan = []
        for c in cards:
            hb = 219456 if (c['bar'] or c['title']) else 0
            bh = [text_h(b, RW - 36576, scale) for b in c['body'] if b.has_text_frame]
            h = hb + 27432 + sum(bh) + 18288 * len(bh) + 27432
            plan.append((c, y, h, bh)); y += h + 45720
        return plan, y
    scale = 1.0
    plan, yend = layout(scale)
    while yend > AY1 and scale > 0.62:
        scale -= 0.06; plan, yend = layout(scale)
    if scale < 1.0:
        for c in cards:
            for b in c['body']:
                if b.has_text_frame: scale_font(b, scale)
    for c, y, h, bh in plan:
        if c['frame']: setpos(c['frame'], RX, y, RW, h)
        if c['bar']: setpos(c['bar'], RX, y, RW, 219456)
        if c['title']: setpos(c['title'], RX + 18288, y + 9144, RW - 640080, 201168)
        if c['badge']: setpos(c['badge'], RX + RW - 603504, y + 36576, 585216, 146304)
        yy = y + (219456 if (c['bar'] or c['title']) else 0) + 27432
        for b, hh in zip([b for b in c['body'] if b.has_text_frame], bh):
            setpos(b, RX + 18288, yy, RW - 36576, hh); b.text_frame.word_wrap = True; yy += hh + 18288
    # --- left column: demo screen
    shot = jpg(f'{IMG}/{uc}_{k}.png')
    frame = slide.shapes.add_shape(1, AX0, AY0, LW, SH); frame.fill.background(); frame.line.color.rgb = RGBColor(0x9a, 0xa7, 0xb5); frame.line.width = Pt(0.75)
    pic = slide.shapes.add_picture(shot, AX0, AY0, LW, SH); pic.name = f'DemoScreen {uc}_{k}'
    frame._element.getparent().remove(frame._element); pic._element.addnext(frame._element)
    add_text(slide, AX0, AY0 + SH + 9144, LW, 128016, f'▶ 화면: {DEMO}  |  {desc(spec)}', 5.5, (0x0f, 0x6d, 0xb3), True)
    # --- reference thumbnails (original V2 manual / requirement figures)
    if pics:
        ty = AY0 + SH + 155448
        add_text(slide, AX0, ty, LW, 109728, '참고 · V2 원본 그림 (CATIA 매뉴얼 / HWO 요구 원문)', 5, (0x5f, 0x6b, 0x77))
        ty += 118872; th = AY1 - ty - 109728
        ws = [p.width / p.height * th for p in pics]
        k2 = min(1.0, (LW - GAP * (len(pics) - 1)) / sum(ws))
        x = AX0; capmap = {id(p): c for c, p in caps}
        for p, w in zip(pics, ws):
            w *= k2; h = th * k2
            setpos(p, x, ty, w, h); p.line.color.rgb = RGBColor(0xcd, 0xd4, 0xdb); p.line.width = Pt(0.5)
            c = capmap.get(id(p))
            if c: setpos(c, x, ty + h + 4572, max(w, 1400000), 100584); scale_font(c, 0.8)
            x += w + GAP
    for c, p in caps:
        if not pics: c._element.getparent().remove(c._element)
    # --- source line
    for s in src:
        para = s.text_frame.paragraphs[-1]; r0 = para.runs[-1] if para.runs else None
        r = para.add_run(); r.text = '  |  Screen: Accommodation Integrated Demo v02 (CATIA-UI 목업)'
        if r0 and r0.font.size: r.font.size = r0.font.size
    log.append(dict(uc=uc, step=k, screen=os.path.basename(shot), state=desc(spec), ref_pics=len(pics), text_scale=round(scale, 2)))

def main():
    log = []
    for f in sorted(glob.glob(SRC + '/*_V2.pptx')):
        uc = re.search(r'OUT-\d+', f).group(0)
        prs = Presentation(f); k = 0
        for s in prs.slides:
            tb = [x for x in s.shapes if x.has_table]
            if tb and 'STEP' in tb[0].table.cell(0, 0).text:
                k += 1; rebuild(s, uc, k, SPEC[uc][k - 1], log)
        assert k == len(SPEC[uc]), (uc, k)
        for sh in prs.slides[0].shapes:
            if sh.has_text_frame and 'Sep. 2026' in sh.text_frame.text:
                for p in sh.text_frame.paragraphs:
                    for r in p.runs: r.text = r.text.replace('Sep. 2026', 'Nov. 2026')
        out = OUT + '/' + os.path.basename(f).replace('_V2.pptx', '_V3.pptx')
        prs.save(out); print(os.path.basename(out), k)
    json.dump(log, open(OUT + '/v3_log.json', 'w'), ensure_ascii=False, indent=1)

if __name__ == '__main__':
    main()
