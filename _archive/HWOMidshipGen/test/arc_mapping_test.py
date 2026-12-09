# v02.2 : HWOMidBridge::CreateBilgeArcSurface angle mapping (frame-plane angles -> sketch arc start / sweep)
# for any sketch axis CATIA may choose (rotated, mirrored): arc = quarter, start in [0,2pi), end < 4pi, same end points / mid point
import math, random
T = 2 * math.pi
def n2(a):
    while a < 0: a += T
    while a >= T: a -= T
    return a
random.seed(1); bad = n = 0
for a0d, a1d in [(-90, 0), (180, 270)]:
    for k in range(2000):
        th = random.uniform(0, T); mir = random.choice([1, -1])
        h = (0, math.cos(th), math.sin(th)); v = (0, -mir * math.sin(th), mir * math.cos(th))
        a0, a1 = math.radians(a0d), math.radians(a1d); am = (a0 + a1) / 2
        P = lambda a: math.atan2(math.cos(a) * v[1] + math.sin(a) * v[2], math.cos(a) * h[1] + math.sin(a) * h[2])
        p0, p1, pm = P(a0), P(a1), P(am)
        s = n2(p0); sw = n2(p1 - p0)
        if n2(pm - p0) > sw: s = n2(p1); sw = n2(p0 - p1)
        ok = 0 <= s < T and s < s + sw < 2 * T and abs(sw - math.pi / 2) < 1e-9
        t = s + sw / 2; y = math.cos(t) * h[1] + math.sin(t) * v[1]; z = math.cos(t) * h[2] + math.sin(t) * v[2]
        ok = ok and math.hypot(y - math.cos(am), z - math.sin(am)) < 1e-9
        e = [(math.cos(x) * h[1] + math.sin(x) * v[1], math.cos(x) * h[2] + math.sin(x) * v[2]) for x in (s, s + sw)]
        w = [(math.cos(a0), math.sin(a0)), (math.cos(a1), math.sin(a1))]
        ok = ok and all(min(math.hypot(p[0] - q[0], p[1] - q[1]) for q in w) < 1e-9 for p in e)
        n += 1; bad += (not ok)
print(f"angle mapping: {n} random sketch axes (incl. mirrored), failures {bad}")
