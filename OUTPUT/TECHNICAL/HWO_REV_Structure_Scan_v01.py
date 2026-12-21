# -*- coding: utf-8 -*-
"""
HWO_REV_Structure_Scan_v01.py  — AVEVA REV(텍스트) 설계 모델 구조 분석 (PC에서 실행, 원본은 읽기만)

사용:
    python HWO_REV_Structure_Scan_v01.py  "D:\\...\\경량모델\\5485-142_BLK.rev"  [배관 이름 일부, 예: EG107]

결과:
    스크립트와 같은 폴더에 HWO_REV_Structure_Scan_<파일명>.txt 를 씁니다 (요약 + 배관 2개 상세).
    이 결과 파일만 Claude에게 보여 주면 됩니다. 원본 REV는 수정·복사하지 않습니다.
필요: Python 3.7 이상, 표준 라이브러리만 사용.
"""
import os
import re
import sys
from collections import Counter, defaultdict

KEYS = {'HEAD', 'MODL', 'CNTB', 'CNTE', 'PRIM', 'OBST', 'INSU', 'COLR', 'END:'}
NPRM = {1: 7, 2: 3, 3: 4, 4: 3, 5: 2, 6: 2, 7: 9, 8: 2, 9: 1, 10: 2}
KIND = {1: 'Pyramid', 2: 'Box', 3: 'RectTorus', 4: 'CircTorus', 5: 'EllipDish', 6: 'SphereDish', 7: 'Snout', 8: 'Cylinder', 9: 'Sphere', 10: 'Line', 11: 'FacetGroup'}
OF = re.compile(r'^([A-Z][A-Z0-9]*) (\d+) of ([A-Z][A-Z0-9]*) (\S+)')


class Tok:
    """숫자 토큰을 줄 단위로 읽는 리더 (90 MB 파일도 한 줄씩 처리)."""
    def __init__(self, f):
        self.f, self.buf, self.ln = f, [], 0

    def line(self):
        self.buf = []
        s = self.f.readline()
        self.ln += 1
        return s

    def num(self):
        while not self.buf:
            s = self.f.readline()
            if not s:
                raise EOFError('파일이 중간에 끝남 (줄 %d)' % self.ln)
            self.ln += 1
            self.buf = s.split()
        return float(self.buf.pop(0))

    def nums(self, n):
        return [self.num() for _ in range(n)]


def scan(path):
    with open(path, 'rb') as fb:
        head = fb.read(64)
    if not head.lstrip(b'\xef\xbb\xbf').startswith(b'HEAD'):
        return None, '텍스트 REV가 아닙니다 (첫 줄이 HEAD 아님). 바이너리 RVM이면 알려 주세요: 첫 64바이트 = %r' % head[:64]
    nodes, stack, kinds, colr, info = [], [], Counter(), {}, {}
    with open(path, 'r', encoding='utf-8-sig', errors='replace') as f:
        t = Tok(f)
        while True:
            raw = f.readline()
            if not raw:
                break
            t.ln += 1
            kw = raw.strip()
            if kw not in KEYS:
                continue
            if kw == 'END:':
                break
            t.buf = []
            t.nums(2)
            t.buf = []
            if kw == 'HEAD':
                info['program'] = t.line().strip(); t.line(); info['date'] = t.line().strip(); t.line(); t.line()
            elif kw == 'MODL':
                info['project'] = t.line().strip(); info['model'] = t.line().strip()
            elif kw == 'CNTB':
                name = t.line().strip(); pos = t.nums(3); mat = int(t.num()); t.buf = []
                nodes.append({'name': name, 'pos': pos, 'mat': mat, 'parent': stack[-1] if stack else -1, 'depth': len(stack), 'prims': [], 'kids': 0})
                if stack:
                    nodes[stack[-1]]['kids'] += 1
                stack.append(len(nodes) - 1)
            elif kw == 'CNTE':
                if stack:
                    stack.pop()
            elif kw == 'COLR':
                c = t.nums(4); t.buf = []; colr[int(c[0])] = c[1:]
            else:
                k = int(t.num()); R = t.nums(12); bb = t.nums(6)
                if k == 11:
                    npoly = int(t.num()); nv = 0
                    for _ in range(npoly):
                        for _ in range(int(t.num())):
                            n = int(t.num()); nv += n; t.nums(6 * n)
                    P = ['polys %d' % npoly, 'verts %d' % nv]
                else:
                    P = t.nums(NPRM.get(k, 0))
                t.buf = []
                kinds[k] += 1
                if stack:
                    nodes[stack[-1]]['prims'].append((kw, k, R, bb, P))
    return {'info': info, 'nodes': nodes, 'kinds': kinds, 'colr': colr}, None


def fmt(v, n=3):
    return ' '.join(('%.' + str(n) + 'f') % x if isinstance(x, float) else str(x) for x in v)


def report(path, M, filt):
    N = M['nodes']; out = []
    w = out.append
    w('HWO REV structure scan v01')
    w('File      : %s  (%.1f MB)' % (os.path.basename(path), os.path.getsize(path) / 1048576))
    for k, v in M['info'].items():
        w('%-10s: %s' % (k, v))
    w('CNTB      : %d   max depth %d' % (len(N), max((n['depth'] for n in N), default=0)))
    w('Primitive : ' + ', '.join('%s %d' % (KIND.get(k, k), c) for k, c in sorted(M['kinds'].items())))
    w('')
    # 1) depth histogram + samples
    w('== 1. 깊이별 노드 수와 이름 예 ==')
    byd = defaultdict(list)
    for n in N:
        byd[n['depth']].append(n)
    for d in sorted(byd):
        L = byd[d]
        w('depth %d : %d' % (d, len(L)))
        for n in L[:6]:
            w('    %s   (자식 %d, PRIM %d)' % (n['name'], n['kids'], len(n['prims'])))
    w('')
    # 2) "TYPE n of OWNER" patterns
    w('== 2. 이름 패턴 "TYPE n of OWNER" (타입 / 소유 타입 / 개수 / 이 노드의 PRIM 종류) ==')
    pat = Counter(); pk = defaultdict(Counter)
    for n in N:
        m = OF.match(n['name'])
        key = (m.group(1), m.group(3)) if m else ('(/이름)' if n['name'].startswith('/') else '(기타)', '')
        pat[key] += 1
        for p in n['prims']:
            pk[key][KIND.get(p[1], p[1]) + ('/OBST' if p[0] != 'PRIM' else '')] += 1
    for (a, b), c in pat.most_common(60):
        w('    %-12s of %-8s %6d   %s' % (a, b, c, ', '.join('%s %d' % x for x in pk[(a, b)].most_common(6))))
    w('')
    # 3) pipe candidates = nodes having children "... of BRANCH ..."
    w('== 3. 배관 후보 (자식 이름에 "of BRANCH" 가 있는 노드) ==')
    br = set()
    for n in N:
        m = OF.match(n['name'])
        if m and m.group(3) in ('BRANCH', 'BRAN') and n['parent'] >= 0:
            br.add(n['parent'])
    w('BRANCH 노드 수 : %d' % len(br))
    pipes = Counter(N[N[b]['parent']]['name'] if N[b]['parent'] >= 0 else '' for b in br)
    w('PIPE 노드 수   : %d' % len(pipes))
    for b in sorted(br, key=lambda i: N[i]['name'])[:25]:
        own = len(N[b]['prims'])
        w('    %s   (자식 %d, BRANCH 직속 PRIM %d %s)' % (N[b]['name'], N[b]['kids'], own, ', '.join('%s %d' % x for x in Counter(KIND.get(p[1], p[1]) for p in N[b]['prims']).most_common(4))))
    w('')
    # 4) detailed dump of 2 branches
    w('== 4. 배관 상세 (BRANCH 2개, 행렬 3행 = r0 r1 r2 t, PRIM 파라미터, bbox) ==')
    cand = sorted(br, key=lambda i: N[i]['name'])
    if filt:
        f2 = [b for b in cand if filt.upper() in N[b]['name'].upper()]
        cand = f2 + [b for b in cand if b not in f2]
    kids = defaultdict(list)
    for i, n in enumerate(N):
        if n['parent'] >= 0:
            kids[n['parent']].append(i)
    lines = 0

    def dump(i, ind):
        nonlocal lines
        n = N[i]
        if lines > 900:
            return
        w('%s[%s]  pos %s  색 %d' % ('  ' * ind, n['name'], fmt(n['pos'], 2), n['mat'])); lines += 1
        for (kw, k, R, bb, P) in n['prims'][:40]:
            w('%s  %s %s  R %s | %s | %s  P %s  bb %s' % ('  ' * ind, kw, KIND.get(k, k), fmt(R[0:4], 5), fmt(R[4:8], 5), fmt(R[8:12], 5),
                                                      fmt(P, 3) if P and isinstance(P[0], float) else ' '.join(map(str, P)), fmt(bb, 2)))
            lines += 1
        if len(n['prims']) > 40:
            w('%s  ... PRIM %d개 더' % ('  ' * ind, len(n['prims']) - 40))
        for c in kids[i]:
            dump(c, ind + 1)

    for b in cand[:2]:
        p = N[b]['parent']
        if p >= 0:
            w('PIPE ' + N[p]['name'])
        dump(b, 1)
        w('')
    return '\n'.join(out) + '\n'


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(2)
    path = sys.argv[1]
    filt = sys.argv[2] if len(sys.argv) > 2 else 'EG107'
    print('읽는 중:', path)
    M, err = scan(path)
    if err:
        print(err)
        sys.exit(1)
    text = report(path, M, filt)
    here = os.path.dirname(os.path.abspath(__file__))
    outp = os.path.join(here, 'HWO_REV_Structure_Scan_%s.txt' % os.path.splitext(os.path.basename(path))[0])
    with open(outp, 'w', encoding='utf-8') as f:
        f.write(text)
    print(text[:3000])
    print('\n결과 파일:', outp)


if __name__ == '__main__':
    main()
