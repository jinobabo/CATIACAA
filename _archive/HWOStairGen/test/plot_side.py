import csv, sys, re
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
files = [('v_default.csv', '기본 H4319 W600 55°'), ('v_A_45.csv', 'A=45°'), ('v_A_65.csv', 'A=65°'), ('v_H_3000_W_800.csv', 'H3000 W800 55°')]
att = sys.argv[1]
plt.rcParams['font.family'] = ['DejaVu Sans']
fig, axs = plt.subplots(1, 4, figsize=(20, 6), sharey=True)
col = {'STRINGER': '#4a6fa5', 'TOP_EXT': '#4a6fa5', 'FOOT': '#4a6fa5', 'RAIL_TOP': '#c0504d', 'RAIL_MID': '#e8a09e', 'POST': '#c0504d', 'SUPPORT': '#7a9a3a'}
for ax, (fn, title) in zip(axs, files):
    for r in csv.reader(open('results/' + fn)):
        if not r or r[0] not in ('M', 'P'): continue
        if r[0] == 'M':
            if abs(float(r[7]) - float(r[10])) > 1 and r[2] != 'SUPPORT': continue
            if r[2] != 'SUPPORT' and float(r[7]) > 6300: continue    # left side only
            ax.plot([float(r[6]), float(r[9])], [float(r[8]), float(r[11])], color=col.get(r[2], 'k'), lw=2.2 if r[2] == 'STRINGER' else 1.4)
            if r[2] == 'SUPPORT': ax.plot([float(r[6])], [float(r[8])], 's', color=col['SUPPORT'])
        else:
            pts = [tuple(map(float, q.split())) for q in r[6].split('|')]
            if r[2] in ('TREAD', 'LANDING', 'LIP'):
                xs = [p[0] for p in pts]; zs = [p[2] for p in pts]
                ax.plot([min(xs), max(xs)], [min(zs), max(zs)] if r[2] == 'LIP' else [zs[0], zs[0]], color='#555', lw=1.2)
    ax.set_title(title); ax.set_aspect('equal'); ax.grid(alpha=.3); ax.set_xlabel('X (mm)')
axs[0].set_ylabel('Z (mm)')
fig.suptitle('HWO Stair planner — side view (left stringer side), X = ship X')
fig.tight_layout(); fig.savefig('results/side_views.png', dpi=110)
