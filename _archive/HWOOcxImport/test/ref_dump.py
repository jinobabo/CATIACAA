#!/usr/bin/env python3
"""Independent reference reader (xml.etree iterparse, no shared code with the C++ core). Same dump format as dump_main.cpp.
   Semantics: objects = Plate/Bracket/Stiffener/EdgeReinforcement/Seam/Hole2DContour in document order; points = Control/Start/
   End/IntermediatePoint under the object's direct OuterContour/TraceLine, consecutive duplicates removed; units -> mm, m2, kg."""
import sys, xml.etree.ElementTree as ET
LEN = {'Um': 1000.0, 'Umm': 1.0, 'Ucm': 10.0, 'Udm': 100.0, 'Ukm': 1e6, 'Uin': 25.4, 'Uft': 304.8}
KIND = {'Plate': 'Plate', 'Bracket': 'Bracket', 'Stiffener': 'Stiffener', 'EdgeReinforcement': 'EdgeReinforcement', 'Seam': 'Seam', 'Hole2DContour': 'Hole2DContour'}
def loc(t): return t.rsplit('}', 1)[-1].split(':')[-1]
def attr(e, n):
    for k, v in e.attrib.items():
        if k.rsplit('}', 1)[-1].split(':')[-1] == n: return v
    return None
def coords(e):
    c = attr(e, 'coordinates'); f = LEN.get(attr(e, 'unit') or '', 1.0)
    return tuple(float(x) * f for x in c.split()[:3])
src = sys.argv[1]
panels, objs = [], []
counts = dict(materials=0, sections=0, holedefs=0, refplanes=0, refs=0)
stack = []
for ev, e in ET.iterparse(src, events=('start', 'end')):
    L = loc(e.tag)
    if ev == 'start':
        stack.append(L)
        if L == 'Panel': panels.append(dict(id=attr(e, 'id') or '', name=attr(e, 'name') or '', tight=attr(e, 'tightness') or '', desc='', n=0, elem=e))
        if L in KIND:
            objs.append(dict(kind=KIND[L], elem=e, panel=len(panels) - 1 if 'Panel' in stack[:-1] else -1))
            if objs[-1]['panel'] >= 0: panels[objs[-1]['panel']]['n'] += 1
        if L == 'Material' and attr(e, 'id') is not None: counts['materials'] += 1
        if L == 'BarSection': counts['sections'] += 1
        if L == 'Hole2D': counts['holedefs'] += 1
        if L == 'RefPlane': counts['refplanes'] += 1
        if attr(e, 'localRef') is not None: counts['refs'] += 1
        continue
    stack.pop()
    if L == 'Description' and stack and stack[-1] == 'Panel': panels[-1]['desc'] += (e.text or '').strip()
def obj_line(o, pname):
    e = o['elem']; pts = []; thk = -1.0; mat = sec = hole = ''; net = -1.0; w = -1.0; org = None
    for ch in e:
        cl = loc(ch.tag)
        if cl in ('OuterContour', 'TraceLine'):
            for p in ch.iter():
                if loc(p.tag) in ('ControlPoint', 'StartPoint', 'EndPoint', 'IntermediatePoint') and attr(p, 'coordinates'):
                    q = coords(p)
                    if not pts or sum(abs(a - b) for a, b in zip(pts[-1], q)) > 1e-6: pts.append(q)
        elif cl == 'PlateMaterial':
            mat = attr(ch, 'localRef') or ''
            for t in ch:
                if loc(t.tag) == 'Thickness': thk = float(attr(t, 'numericvalue')) * LEN.get(attr(t, 'unit') or '', 1.0)
        elif cl == 'MaterialRef': mat = attr(ch, 'localRef') or ''
        elif cl == 'SectionRef': sec = attr(ch, 'localRef') or ''
        elif cl == 'HoleRef': hole = attr(ch, 'localRef') or ''
        elif cl == 'NetArea': net = float(attr(ch, 'numericvalue')) * {'Um2': 1.0, 'Umm2': 1e-6, 'Ucm2': 1e-4}.get(attr(ch, 'unit') or '', 1.0)
        elif cl == 'PhysicalProperties':
            for t in ch:
                if loc(t.tag) == 'DryWeight': w = float(attr(t, 'numericvalue')) * {'UKg': 1.0, 'Ukg': 1.0, 'Ut': 1000.0, 'Utonne': 1000.0, 'Ug': 1e-3}.get(attr(t, 'unit') or '', 1.0)
        elif cl == 'Transformation':
            for t in ch:
                if loc(t.tag) == 'Origin': org = coords(t)
    s = 'O\t%s\t%s\t%s\t%s\t%d\t%.4f\t%s\t%s\t%s\t%.6f\t%.3f' % (o['kind'], attr(e, 'id') or '', attr(e, 'name') or '', pname, len(pts), thk, mat, sec, hole, net, w)
    s += ('\t%.3f,%.3f,%.3f\t%.3f,%.3f,%.3f' % (pts[0] + pts[-1])) if pts else '\t\t'
    s += ('\t%.3f,%.3f,%.3f' % org) if org else '\t'
    return s
kc = {k: 0 for k in KIND.values()}
for o in objs: kc[o['kind']] += 1
print('#counts panels=%d plates=%d brackets=%d stiffeners=%d edges=%d seams=%d holes=%d materials=%d sections=%d holedefs=%d refplanes=%d refs=%d ok=1' % (
    len(panels), kc['Plate'], kc['Bracket'], kc['Stiffener'], kc['EdgeReinforcement'], kc['Seam'], kc['Hole2DContour'],
    counts['materials'], counts['sections'], counts['holedefs'], counts['refplanes'], counts['refs']))
for p in panels: print('P\t%s\t%s\t%s\t%s\t%d' % (p['id'], p['name'], p['desc'], p['tight'], p['n']))
for o in objs: print(obj_line(o, panels[o['panel']]['name'] if o['panel'] >= 0 else ''))
