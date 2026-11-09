// HWOPidSvg.cpp (v01) — SVG preview of one planned view (sheet mm, as it would appear on the drawing). No CAA.
#include "HWOPidModel.h"
#include <cmath>
#include <cstdio>
#include <algorithm>

namespace HWOPID {

static std::string Esc(const std::string &s)
{
  std::string o;
  for (char c : s) { if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '&') o += "&amp;"; else if (c == '"') o += "&quot;"; else o += c; }
  return o;
}
static const char *Col(const std::string &key)
{
  static const char *pal[] = { "#1b9e77", "#d95f02", "#7570b3", "#e7298a", "#66a61e", "#e6ab02", "#a6761d", "#1f78b4" };
  unsigned h = 2166136261u; for (char c : key) { h ^= (unsigned char)c; h *= 16777619u; }
  return pal[h % 8];
}

std::string Svg(const Plan &p, const Model &m, const Rule &r, int vi)
{
  if (vi < 0 || vi >= (int)p.views.size()) return "";
  const PView &v = p.views[vi]; const std::string &vn = v.def.name;
  const double S = v.def.scale;
  auto X = [&](double u) { return u * S; };
  auto Y = [&](double vv) { return -vv * S; };
  double x0 = X(v.umin), x1 = X(v.umax), y0 = Y(v.vmax), y1 = Y(v.vmin);
  auto grow = [&](double u, double vv) { x0 = std::min(x0, X(u)); x1 = std::max(x1, X(u)); y0 = std::min(y0, Y(vv)); y1 = std::max(y1, Y(vv)); };
  for (auto &t : p.texts) if (t.view == vn) { grow(t.pos.u - t.w, t.pos.v - t.h); grow(t.pos.u + t.w, t.pos.v + t.h); }
  for (auto &d : p.dims) if (d.view == vn) { if (d.dir == 'H') grow(d.pt.u, d.lineOffset - 4 / S); else grow(d.lineOffset - 4 / S, d.pt.v); }
  for (auto &l : p.lines) if (l.view == vn) { grow(l.a.u, l.a.v); grow(l.b.u, l.b.v); }
  const double mg = 15;
  char b[1024]; std::string s;
  snprintf(b, sizeof b, "<svg xmlns='http://www.w3.org/2000/svg' viewBox='%.2f %.2f %.2f %.2f' width='%.0fmm' height='%.0fmm' font-family='Arial' >\n",
           x0 - mg, y0 - mg, (x1 - x0) + 2 * mg, (y1 - y0) + 2 * mg, (x1 - x0) + 2 * mg, (y1 - y0) + 2 * mg);
  s += b;
  s += "<rect x='-100000' y='-100000' width='200000' height='200000' fill='#ffffff'/>\n";
  snprintf(b, sizeof b, "<text x='%.2f' y='%.2f' font-size='4' font-weight='bold'>%s  (1/%.0f)</text>\n", x0 - mg + 2, y0 - mg + 6, Esc(vn).c_str(), 1.0 / S); s += b;
  snprintf(b, sizeof b, "<rect x='%.2f' y='%.2f' width='%.2f' height='%.2f' fill='none' stroke='#999' stroke-width='0.25' stroke-dasharray='2 1'/>\n", X(v.umin), Y(v.vmax), X(v.umax) - X(v.umin), Y(v.vmin) - Y(v.vmax)); s += b;

  // model: pipes (clipped to the area) and items
  for (auto &id : v.itemIds) {
    for (auto &it : m.items) {
      if (it.id != id) continue;
      auto f = it.attr.find("LINE"); const char *c = Col(f == it.attr.end() ? it.id : f->second);
      if (it.kind == K_PIPE) {
        for (size_t k = 0; k + 1 < it.pts.size(); ++k) {
          V3 a = it.pts[k], bb = it.pts[k + 1];
          // simple clip by sampling (preview only)
          const int n = 64; V2 prev; bool pin = false;
          for (int i = 0; i <= n; ++i) {
            double t = (double)i / n; V3 q(a.x + (bb.x - a.x) * t, a.y + (bb.y - a.y) * t, a.z + (bb.z - a.z) * t);
            bool in = InBox(v.def, q); V2 pq = Project(v, q);
            if (in && pin) { snprintf(b, sizeof b, "<line x1='%.2f' y1='%.2f' x2='%.2f' y2='%.2f' stroke='%s' stroke-width='%.2f' stroke-linecap='round'/>\n", X(prev.u), Y(prev.v), X(pq.u), Y(pq.v), c, std::max(0.35, it.od * S)); s += b; }
            prev = pq; pin = in;
          }
        }
      } else {
        V2 q = Project(v, it.pts[0]); double h = 1.2;
        if (it.kind == K_SUPPORT) snprintf(b, sizeof b, "<path d='M%.2f %.2fl%.2f %.2fl%.2f 0z' fill='#555'/>\n", X(q.u) - h, Y(q.v) + h, h, -2 * h, h);
        else snprintf(b, sizeof b, "<rect x='%.2f' y='%.2f' width='%.2f' height='%.2f' fill='%s'/>\n", X(q.u) - h, Y(q.v) - h, 2 * h, 2 * h, it.kind == K_EQUIPMENT ? "#888" : "#333");
        s += b;
      }
    }
  }
  for (auto &c : p.circles) if (c.view == vn) { snprintf(b, sizeof b, "<circle cx='%.2f' cy='%.2f' r='%.2f' fill='none' stroke='#c00' stroke-width='0.3'/>\n", X(c.c.u), Y(c.c.v), c.r * S); s += b; }
  for (auto &l : p.lines) if (l.view == vn) {
    const char *col = l.kind == "RULER" ? "#000" : (l.kind == "SLOPE" ? "#06c" : "#c00");
    snprintf(b, sizeof b, "<line x1='%.2f' y1='%.2f' x2='%.2f' y2='%.2f' stroke='%s' stroke-width='0.25'/>\n", X(l.a.u), Y(l.a.v), X(l.b.u), Y(l.b.v), col); s += b;
  }
  // dimensions
  for (auto &d : p.dims) if (d.view == vn) {
    double ru = d.dir == 'H' ? d.ref0.u : d.lineOffset, rv = d.dir == 'H' ? d.lineOffset : d.ref0.v;
    double pu = d.dir == 'H' ? d.pt.u : d.lineOffset, pv = d.dir == 'H' ? d.lineOffset : d.pt.v;
    snprintf(b, sizeof b, "<line x1='%.2f' y1='%.2f' x2='%.2f' y2='%.2f' stroke='#090' stroke-width='0.15' stroke-dasharray='1 1'/>\n", X(d.ref0.u), Y(d.ref0.v), X(d.ref1.u), Y(d.ref1.v)); s += b;
    snprintf(b, sizeof b, "<line x1='%.2f' y1='%.2f' x2='%.2f' y2='%.2f' stroke='#090' stroke-width='0.15'/>\n", X(d.pt.u), Y(d.pt.v), X(pu), Y(pv)); s += b;
    snprintf(b, sizeof b, "<line x1='%.2f' y1='%.2f' x2='%.2f' y2='%.2f' stroke='#090' stroke-width='0.25' marker-start='url(#a)' marker-end='url(#a)'/>\n", X(ru), Y(rv), X(pu), Y(pv)); s += b;
    double tu = (ru + pu) * 0.5, tv = (rv + pv) * 0.5;
    if (d.dir == 'H') snprintf(b, sizeof b, "<text x='%.2f' y='%.2f' font-size='2' fill='#090' text-anchor='middle'>%.0f</text>\n", X(tu), Y(tv) - 0.6, std::fabs(d.value));
    else snprintf(b, sizeof b, "<text x='%.2f' y='%.2f' font-size='2' fill='#090' text-anchor='middle' transform='rotate(-90 %.2f %.2f)'>%.0f</text>\n", X(tu) - 0.6, Y(tv), X(tu) - 0.6, Y(tv), std::fabs(d.value));
    s += b;
  }
  // texts
  for (auto &t : p.texts) if (t.view == vn) {
    double cx = X(t.pos.u), cy = Y(t.pos.v), w = t.w * S, h = t.h * S;
    const char *col = t.kind == "LABEL" ? "#000" : (t.kind == "RULER" ? "#000" : "#a0a");
    if (t.leader) { snprintf(b, sizeof b, "<line x1='%.2f' y1='%.2f' x2='%.2f' y2='%.2f' stroke='#666' stroke-width='0.15'/><circle cx='%.2f' cy='%.2f' r='0.35' fill='#666'/>\n", cx, cy, X(t.leaderTo.u), Y(t.leaderTo.v), X(t.leaderTo.u), Y(t.leaderTo.v)); s += b; }
    snprintf(b, sizeof b, "<g transform='rotate(%.2f %.2f %.2f)'>", -t.angleDeg, cx, cy); s += b;
    if (t.frame) {
      if (t.frame == 5) snprintf(b, sizeof b, "<rect x='%.2f' y='%.2f' width='%.2f' height='%.2f' rx='%.2f' fill='#fff' stroke='%s' stroke-width='0.25'/>", cx - w / 2, cy - h / 2, w, h, h / 2, col);
      else if (t.frame == 4) snprintf(b, sizeof b, "<path d='M%.2f %.2fL%.2f %.2fL%.2f %.2fz' fill='#fff' stroke='%s' stroke-width='0.25'/>", cx - w / 2, cy + h / 2, cx + w / 2, cy + h / 2, cx, cy - h / 2 - 1, col);
      else if (t.frame == 3) snprintf(b, sizeof b, "<path d='M%.2f %.2fH%.2fL%.2f %.2fL%.2f %.2fH%.2fz' fill='#fff' stroke='%s' stroke-width='0.25'/>", cx - w / 2, cy - h / 2, cx + w / 2, cx + w / 2 + h / 2, cy, cx + w / 2, cy + h / 2, cx - w / 2, col);
      else snprintf(b, sizeof b, "<rect x='%.2f' y='%.2f' width='%.2f' height='%.2f' fill='#fff' stroke='%s' stroke-width='0.25'/>", cx - w / 2, cy - h / 2, w, h, col);
      s += b;
    }
    // lines of text
    std::vector<std::string> ln; std::string cur; for (char c : t.text) { if (c == '\n') { ln.push_back(cur); cur.clear(); } else cur += c; } ln.push_back(cur);
    double lh = t.height * 1.5, y = cy - (ln.size() - 1) * lh / 2 + t.height * 0.35;
    for (auto &l : ln) { snprintf(b, sizeof b, "<text x='%.2f' y='%.2f' font-size='%.2f' fill='%s' text-anchor='middle'%s>%s</text>", cx, y, t.height, col, t.underline ? " text-decoration='underline'" : "", Esc(l).c_str()); s += b; y += lh; }
    s += "</g>\n";
  }
  s += "<defs><marker id='a' viewBox='0 0 10 10' refX='5' refY='5' markerWidth='4' markerHeight='4' orient='auto-start-reverse'><path d='M0 2L10 5L0 8z' fill='#090'/></marker></defs>\n";
  s += "</svg>\n";
  (void)r;
  return s;
}

} // namespace HWOPID
