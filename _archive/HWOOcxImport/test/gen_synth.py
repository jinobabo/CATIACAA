#!/usr/bin/env python3
"""Synthetic OCX 3.1.0 generator (not HWO data) for size / speed / parity tests. usage: gen_synth.py <panels> <out>"""
import sys, math
n, out = int(sys.argv[1]), sys.argv[2]
NS = 'https://3docx.org/fileadmin//ocx_schema//V310//OCX_Schema.xsd'
w = open(out, 'w', encoding='utf-8'); W = w.write
W('<?xml version="1.0" encoding="UTF-8"?>\n<ocx:ocxXML schemaVersion="3.1.0" xmlns:ocx="%s">\n' % NS)
W('  <ocx:Header name="SYN" originating_system="gen_synth" application_version="1" time_stamp="2026-12-08T09:00:00+09:00"/>\n')
W('  <ocx:Vessel id="v" name="SYN/A"><ocx:DistanceTolerance numericvalue="1" unit="Umm"/>\n')
oid = 0
def nid():
    global oid; oid += 1; return 'n%d' % oid
for p in range(n):
    x0 = (p % 50) * 2.0; z = 2.0 + (p // 50) * 0.5
    W('    <ocx:Panel id="p%d" name="PAN_%d" ocx:GUIDRef="g-p%d" ocx:functionType="UNDEFINED: Miscellaneous" ocx:tightness="%s">\n' % (p, p, p, 'WaterTight' if p % 7 == 0 else 'NonTight'))
    W('      <ocx:Description>%s</ocx:Description>\n      <ocx:ComposedOf>\n' % ('General Deck' if p % 3 == 0 else 'Girder'))
    # plate: deck 2 m x 8 m, contour = NURBS polyline with 600 control points (like the 508-point plates of H2597_A)
    W('        <ocx:Plate id="%s" name="P:%d">\n          <ocx:PhysicalProperties><ocx:DryWeight numericvalue="%.3f" unit="UKg"/></ocx:PhysicalProperties>\n' % (nid(), p, 16 * 12 * 7.85))
    W('          <ocx:NetArea numericvalue="16" unit="Um2"/>\n          <ocx:OuterContour><ocx:NURBS3D id="%s"><ocx:NURBSproperties degree="3" numCtrlPts="601"/><ocx:ControlPtList>\n' % nid())
    corners = [(x0, -4), (x0 + 2, -4), (x0 + 2, 4), (x0, 4), (x0, -4)]
    pts = []
    for a, b in zip(corners, corners[1:]):
        for k in range(150): t = k / 150.0; pts.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
    pts.append(corners[0])
    for (x, y) in pts: W('            <ocx:ControlPoint coordinates="%.5f %.5f %.3f" unit="Um" weight="1"/>\n' % (x, y, z))
    W('          </ocx:ControlPtList></ocx:NURBS3D></ocx:OuterContour>\n')
    W('          <ocx:PlateMaterial localRef="m1" ocx:refType="ocx:Material"><ocx:Thickness numericvalue="0.012" unit="Um"/></ocx:PlateMaterial>\n        </ocx:Plate>\n')
    W('        <ocx:Bracket id="%s" name="B:%d" ocx:functionType="BRACKET"><ocx:PlateMaterial localRef="m1" ocx:refType="ocx:Material"><ocx:Thickness numericvalue="12" unit="Umm"/></ocx:PlateMaterial><ocx:OuterContour><ocx:CompositeCurve3D id="%s">' % (nid(), p, nid()))
    tri = [(x0 + .5, 0, z), (x0 + .9, 0, z), (x0 + .5, 0, z - .3), (x0 + .5, 0, z)]
    for a, b in zip(tri, tri[1:]): W('<ocx:Line3D id="%s"><ocx:StartPoint coordinates="%.3f %.3f %.3f" unit="Um"/><ocx:EndPoint coordinates="%.3f %.3f %.3f" unit="Um"/></ocx:Line3D>' % ((nid(),) + a + b))
    W('</ocx:CompositeCurve3D></ocx:OuterContour></ocx:Bracket>\n      </ocx:ComposedOf>\n      <ocx:StiffenedBy>\n')
    for s in range(4):
        y = -3 + s * 2
        W('        <ocx:Stiffener id="%s" name="S:%d_%d"><ocx:TraceLine><ocx:CompositeCurve3D id="%s"><ocx:Line3D id="%s"><ocx:StartPoint coordinates="%.3f %.3f %.3f" unit="Um"/><ocx:EndPoint coordinates="%.3f %.3f %.3f" unit="Um"/></ocx:Line3D></ocx:CompositeCurve3D></ocx:TraceLine>'
          '<ocx:MaterialRef localRef="m1" ocx:refType="ocx:Material"/><ocx:SectionRef localRef="s1" ocx:refType="ocx:BarSection"/><ocx:Inclination><ocx:WebDirection direction="0 0 -1"/><ocx:FlangeDirection direction="0 -1 0"/></ocx:Inclination></ocx:Stiffener>\n' % (nid(), p, s, nid(), nid(), x0, y, z, x0 + 2, y, z))
    W('      </ocx:StiffenedBy>\n      <ocx:CutBy><ocx:Hole2DContour id="%s" name="O:%d"><ocx:HoleRef localRef="h1" ocx:refType="ocx:Hole2D"/><ocx:Transformation><ocx:Origin coordinates="%.3f 0 %.3f" unit="Um"/><ocx:PrimaryAxis direction="1 0 0"/><ocx:SecondaryAxis direction="0 1 0"/></ocx:Transformation></ocx:Hole2DContour></ocx:CutBy>\n    </ocx:Panel>\n' % (nid(), p, x0 + 1, z))
W('  </ocx:Vessel>\n  <ocx:ClassCatalogue id="cat"><ocx:Material id="m1" name="A" ocx:grade="A"/>\n')
W('    <ocx:BarSection id="s1" name="200X90X10/14 A"><ocx:LBar><ocx:Height numericvalue="0.2" unit="Um"/><ocx:Width numericvalue="0.09" unit="Um"/></ocx:LBar></ocx:BarSection>\n')
W('    <ocx:Hole2D id="h1" name="C*500"><ocx:ParametricCircle id="pc"><ocx:Diameter numericvalue="0.5" unit="Um"/></ocx:ParametricCircle></ocx:Hole2D>\n  </ocx:ClassCatalogue>\n</ocx:ocxXML>\n')
w.close()
