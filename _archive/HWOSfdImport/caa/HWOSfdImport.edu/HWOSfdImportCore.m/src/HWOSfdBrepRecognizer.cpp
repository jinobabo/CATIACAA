// =====================================================================
// HWOSfdBrepRecognizer.cpp  -  v05
// Line-by-line port of tools/step_to_sfd_params.py v03 (analyse / profile_section /
// build / add_boundary_lines / grid output). Keep both in step: the offline parity
// test (test/brep_parity.sh) compares this class with the Python tool on the same B-Rep.
// =====================================================================
#include "HWOSfdBrepRecognizer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <regex>
#include <set>

namespace hwo {

namespace {

const char AX[] = "XYZ";
typedef double V3[3];

double C(const Vec3& v, int i) { return i == 0 ? v.x : (i == 1 ? v.y : v.z); }

int AxisOf(const Vec3& n, double tol = 1e-4)
{
    for (int i = 0; i < 3; ++i) if (std::fabs(std::fabs(C(n, i)) - 1) < tol) return i;
    return -1;
}

double RoundTo(double v, int digits) { double s = std::pow(10.0, digits); return std::round(v * s) / s; }
long long Key(double v, int digits) { return (long long)std::llround(v * std::pow(10.0, digits)); }

// python: ('%.1f' % v).rstrip('0').rstrip('.')
std::string Fmt1(double v)
{
    char b[64]; std::snprintf(b, sizeof b, "%.1f", v);
    std::string s(b);
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}
// python cell(): ('%.3f' % v).rstrip('0').rstrip('.')
std::string Num(double v)
{
    char b[64]; std::snprintf(b, sizeof b, "%.3f", v);
    std::string s(b);
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

struct P2 { double u, v; };

struct Width { double total = 0, a = 0, b = 0; };
// total inside length of the line v = const through the closed polygon (python poly_width)
Width PolyWidth(const std::vector<P2>& poly, double v)
{
    std::vector<double> xs;
    for (size_t k = 0; k < poly.size(); ++k) {
        const P2& a = poly[k]; const P2& b = poly[(k + 1) % poly.size()];
        if ((a.v <= v && v < b.v) || (b.v <= v && v < a.v))
            xs.push_back(a.u + (v - a.v) * (b.u - a.u) / (b.v - a.v));
    }
    std::sort(xs.begin(), xs.end());
    Width w;
    for (size_t i = 0; i + 1 < xs.size(); i += 2) w.total += xs[i + 1] - xs[i];
    if (!xs.empty()) { w.a = xs.front(); w.b = xs.back(); }
    return w;
}

struct Analysis {
    std::string kind;            // REVIEW | FB | PLATE | PROFILE
    std::string why;
    int il = 0, ia = 0, ib = 0, it = 0, ih = 0;
    double ext[3] = { 0, 0, 0 };
    double T = 0, H = 0;
    bool slanted = false;
    std::vector<P2> poly;
    std::map<int, std::vector<double>> planes;   // axis -> sorted |d| (3 decimals)
    std::vector<double> radii;
};

struct Section {
    std::string type;            // FB | L | T | HP | UNKNOWN
    double tw = 0, H = 0, bf = 0, tf = 0;
    int it = 0;
    double w0 = 0, w1 = 0;
    int flangeSide = 0;
};

Analysis Analyse(const BrepSolid& s, const RecognizeOptions& a)
{
    Analysis r;
    for (int i = 0; i < 3; ++i) r.ext[i] = C(s.hi, i) - C(s.lo, i);
    int il = 0;
    for (int i = 1; i < 3; ++i) if (r.ext[i] > r.ext[il]) il = i;
    r.il = il;
    std::vector<const BrepFace*> ends, others;
    for (const BrepFace& f : s.faces) {
        if (f.planar && AxisOf(f.n) == il) ends.push_back(&f); else others.push_back(&f);
    }
    bool prismatic = true;
    for (const BrepFace* f : others) {
        bool ok = (f->planar && std::fabs(C(f->n, il)) < 1e-6) || (f->kind == BrepSurfKind::Cylinder && AxisOf(f->axis) == il);
        if (!ok) { prismatic = false; break; }
    }
    if (ends.size() < 2 || !prismatic) {
        r.kind = "REVIEW"; r.why = "non-prismatic or endcut / skew geometry (SDD detail)";
        return r;
    }
    const BrepFace* end = ends[0];
    for (const BrepFace* f : ends) if (C(f->loops[0][0], il) < C(end->loops[0][0], il)) end = f;
    int ax[2], k = 0;
    for (int i = 0; i < 3; ++i) if (i != il) ax[k++] = i;
    r.ia = ax[0]; r.ib = ax[1];
    for (const Vec3& p : end->loops[0]) r.poly.push_back(P2{ C(p, r.ia), C(p, r.ib) });

    bool curved = false, slanted = false;
    std::set<std::vector<long long>> sides; int nonPlanar = 0;
    std::map<int, std::set<long long>> planes;
    std::set<long long> radii;
    for (const BrepFace* f : others) {
        if (f->kind == BrepSurfKind::Cylinder) { curved = true; radii.insert(Key(f->radius, 1)); }
        if (f->planar) {
            if (AxisOf(f->n) < 0) slanted = true;
            sides.insert({ Key(f->n.x, 4), Key(f->n.y, 4), Key(f->n.z, 4), Key(f->d, 2) });
            int an = AxisOf(f->n);
            if (an >= 0) planes[an].insert(Key(std::fabs(f->d), 3));
        } else ++nonPlanar;
    }
    for (auto& kv : planes) for (long long v : kv.second) r.planes[kv.first].push_back(v / 1000.0);
    for (long long v : radii) r.radii.push_back(v / 10.0);
    int nside = (int)sides.size() + nonPlanar;
    if (nside == 4 && !curved && !slanted) {
        double ea = r.ext[r.ia], eb = r.ext[r.ib];
        if (ea <= eb) { r.it = r.ia; r.ih = r.ib; } else { r.it = r.ib; r.ih = r.ia; }
        r.T = r.ext[r.it]; r.H = r.ext[r.ih];
        r.kind = (r.H / r.T <= a.fbMaxRatio && r.H <= a.fbMaxHeight) ? "FB" : "PLATE";
        return r;
    }
    r.kind = "PROFILE";
    r.slanted = slanted;
    return r;
}

// python profile_section(res, attach_axis, attach_val, free_dir)
Section ProfileSection(const Analysis& r, int ih, double attachVal, int freeDir)
{
    Section sec;
    int it = (r.ib == ih) ? r.ia : r.ib;
    bool uIsA = (it == r.ia);
    std::vector<P2> poly = r.poly;
    if (!uIsA) for (P2& p : poly) std::swap(p.u, p.v);       // u = thickness axis, v = height axis
    double H = r.ext[ih];
    auto at = [&](double frac) { return PolyWidth(poly, attachVal + freeDir * H * frac); };
    Width web = at(0.05);
    double tw = web.total;
    double fbest = 0; Width wbest; bool firstS = true;
    for (int k = 200; k < 400; ++k) {
        Width w = at(k / 400.0);
        if (firstS || w.total > wbest.total) { wbest = w; fbest = k / 400.0; firstS = false; }
    }
    double bfree = wbest.total, tf = 0;
    if (bfree > 1.5 * tw) {
        for (int k = 0; k < 2000; ++k) {
            double frac = 1 - (k + 0.5) / 2000;
            if (at(frac).total >= 0.9 * bfree) tf = H * (k + 1) / 2000;
            else if (frac < fbest) break;
        }
    }
    double fe = attachVal + freeDir * H;
    std::vector<double> cand;
    auto pit = r.planes.find(ih);
    if (pit != r.planes.end())
        for (double pv : pit->second) { double c = std::fabs(pv - fe); if (0 < c && c < H) cand.push_back(c); }
    if (tf != 0 && !cand.empty()) {
        double best = cand[0];
        for (double c : cand) if (std::fabs(c - tf) < std::fabs(best - tf)) best = c;
        tf = best;
    }
    sec.tw = tw; sec.H = H; sec.bf = bfree; sec.tf = tf; sec.it = it; sec.w0 = web.a; sec.w1 = web.b;
    double left = web.a - wbest.a, right = wbest.b - web.b;
    if (r.slanted) { sec.type = "HP"; sec.flangeSide = left > right ? -1 : 1; }
    else if (std::min(left, right) > 2 * tw) { sec.type = "T"; sec.flangeSide = 0; }
    else if (std::max(left, right) > tw) { sec.type = "L"; sec.flangeSide = left > right ? -1 : 1; }
    else sec.type = "UNKNOWN";
    return sec;
}

struct Member {
    const BrepSolid* s;
    Analysis r;
};

struct StiffInfo { const BrepSolid* p = NULL; int ih = 0; double val = 0; int free = 0; Section sec; bool set = false; };

struct GridKey { std::string label; int axis; bool operator<(const GridKey& o) const { return label < o.label || (label == o.label && axis < o.axis); } };

struct PlateBounds { std::string name; char uAxis, vAxis; double uMin, uMax, vMin, vMax; };

const std::map<std::string, std::string>& SrsPrefix()
{
    static const std::map<std::string, std::string> m = {
        { "L", "LONG" }, { "LP", "LONG" }, { "LONG", "LONG" }, { "FR", "CROSS" }, { "F", "CROSS" }, { "CROSS", "CROSS" },
        { "DK", "DECK" }, { "D", "DECK" }, { "DECK", "DECK" } };
    return m;
}

} // namespace

const std::vector<std::string>& SfdBrepRecognizer::Columns()
{
    static const std::vector<std::string> cols = {
        "member_id", "source_name", "member_type", "section_type", "section", "catalog_name",
        "thickness", "height", "length", "flange_width", "flange_thickness", "fillet_radii",
        "length_axis", "thickness_axis", "height_axis",
        "p0_x", "p0_y", "p0_z", "p1_x", "p1_y", "p1_z", "web_dx", "web_dy", "web_dz",
        "flange_dx", "flange_dy", "flange_dz", "anchor",
        "plane_nx", "plane_ny", "plane_nz", "plane_offset", "throw_dx", "throw_dy", "throw_dz",
        "u_axis", "u_min", "u_max", "v_axis", "v_min", "v_max",
        "support_ref", "grid_ref", "plane_grid", "trace_mode", "web_grid", "support_grid", "end_limit",
        "material", "grade", "status", "note" };
    return cols;
}

void SfdBrepRecognizer::Run(std::vector<BrepSolid> solids)
{
    rows_.clear(); grid_.clear();
    const double tol = opt_.tol;
    // ---- unique names (python: name_001, name_002 for duplicates) ----------------------
    std::map<std::string, int> cnt, seen;
    for (BrepSolid& s : solids) { BrepComputeSolid(s); cnt[s.name]++; }
    for (BrepSolid& s : solids)
        if (cnt[s.name] > 1) { char b[16]; std::snprintf(b, sizeof b, "_%03d", ++seen[s.name]); s.name += b; }

    std::vector<Member> mem;
    for (const BrepSolid& s : solids) mem.push_back(Member{ &s, Analyse(s, opt_) });
    std::vector<const Member*> plates;
    for (const Member& m : mem) if (m.r.kind == "PLATE") plates.push_back(&m);

    struct Contact { const BrepSolid* p; int ipn; double pv; int free; };
    auto contactPlate = [&](const BrepSolid& s, Contact& c) -> bool {
        for (const Member* pm : plates) {
            const BrepSolid& p = *pm->s;
            if (&p == &s) continue;
            int ipn = pm->r.it;
            double vals[2] = { C(s.lo, ipn), C(s.hi, ipn) }, pvs[2] = { C(p.lo, ipn), C(p.hi, ipn) };
            for (double val : vals) for (double pv : pvs) {
                if (std::fabs(val - pv) >= tol) continue;
                bool inside = true;
                for (int k = 0; k < 3; ++k) if (k != ipn && !(C(s.lo, k) >= C(p.lo, k) - tol && C(s.hi, k) <= C(p.hi, k) + tol)) inside = false;
                if (inside) { c = Contact{ &p, ipn, pv, val == C(s.lo, ipn) ? 1 : -1 }; return true; }
            }
        }
        return false;
    };

    static const std::regex gridRe("(?:^|[-_ ])([A-Z]{1,3})\\.?(\\d+)$");
    // ---- support, section, grid votes ------------------------------------------------
    std::map<GridKey, std::vector<std::pair<double, int>>> votes;   // insertion-ordered counter
    std::vector<GridKey> voteOrder;
    std::map<std::string, StiffInfo> stiff;
    struct Moulded { int ih; double val; int throwDir; };
    std::map<std::string, Moulded> plateMoulded;
    for (const Member& m : mem) {
        const Analysis& r = m.r; const BrepSolid& s = *m.s;
        if (r.kind != "FB" && r.kind != "PROFILE") continue;
        StiffInfo si; Contact c;
        if (contactPlate(s, c)) {
            si.p = c.p; si.ih = c.ipn; si.val = c.pv; si.free = c.free;
            plateMoulded[c.p->name] = Moulded{ c.ipn, c.pv, -c.free };
        } else {
            si.ih = r.kind == "FB" ? r.ih : r.ib;
            bool mx = opt_.supportSide == "max";
            si.val = mx ? C(s.hi, si.ih) : C(s.lo, si.ih);
            si.free = mx ? -1 : 1;
        }
        if (r.kind == "PROFILE") si.sec = ProfileSection(r, si.ih, si.val, si.free);
        else { si.sec.type = "FB"; si.sec.tw = r.T; si.sec.H = r.H; si.sec.it = r.it; si.sec.w0 = C(s.lo, r.it); si.sec.w1 = C(s.hi, r.it); }
        si.set = true;
        stiff[s.name] = si;
        std::smatch g;
        if (std::regex_search(s.name, g, gridRe)) {
            int n = std::atoi(g[2].str().c_str());
            if (n) {
                GridKey key{ g[1].str(), si.sec.it };
                if (!votes.count(key)) voteOrder.push_back(key);
                auto& lst = votes[key];
                for (double face : { si.sec.w0, si.sec.w1 }) {
                    double v = RoundTo(face / n, 1);
                    bool found = false;
                    for (auto& e : lst) if (e.first == v) { e.second++; found = true; break; }
                    if (!found) lst.push_back(std::make_pair(v, 1));
                }
            }
        }
    }
    std::map<GridKey, double> grid;
    for (const GridKey& key : voteOrder) {
        const auto& lst = votes[key];
        const std::pair<double, int>* best = &lst[0];
        for (const auto& e : lst) if (e.second > best->second) best = &e;   // first max = Counter.most_common
        if (best->second >= 2) grid[key] = best->first;
    }

    // ---- rows ----------------------------------------------------------------------------
    struct GL { char axis; std::string name; double pos; std::string fam; int idx; double sp, base; };
    std::vector<GL> lines;
    auto addLine = [&](const GL& l) { for (const GL& e : lines) if (e.axis == l.axis && e.name == l.name) return; lines.push_back(l); };
    std::map<std::string, std::string> plateGrid;
    std::vector<PlateBounds> plateBounds;
    std::vector<const Member*> order;
    for (const Member& m : mem) if (m.r.kind == "PLATE") order.push_back(&m);
    for (const Member& m : mem) if (m.r.kind != "PLATE") order.push_back(&m);

    std::vector<std::pair<int, ParamRow>> out;
    for (const Member* pm : order) {
        const BrepSolid& s = *pm->s; const Analysis& r = pm->r;
        ParamRow row;
        row["member_id"] = s.name; row["source_name"] = s.sourceName; row["status"] = "OK"; row["note"] = "";
        int il = r.il;
        auto sit = stiff.find(s.name);
        if (r.kind == "REVIEW" || (r.kind == "PROFILE" && sit != stiff.end() && sit->second.sec.type == "UNKNOWN")) {
            row["member_type"] = "REVIEW"; row["status"] = "REVIEW"; row["thickness"] = "0"; row["height"] = "0";
            row["length"] = Num(r.ext[il]); row["note"] = r.why.empty() ? "unrecognised section" : r.why;
            out.push_back(std::make_pair(2, row)); continue;
        }
        if (r.kind == "PLATE") {
            int it = r.it, ih = r.ih;
            std::string pgrid, how; double mv; int thr;
            auto pmIt = plateMoulded.find(s.name);
            if (pmIt != plateMoulded.end()) {
                mv = pmIt->second.val; thr = pmIt->second.throwDir; how = "moulded = stiffener side";
                pgrid = std::string("DECK_") + AX[it] + Fmt1(mv);
                addLine(GL{ AX[it], pgrid, mv, pgrid, 0, 0.0, mv });
                plateGrid[s.name] = pgrid;
            } else {
                mv = (C(s.lo, it) + C(s.hi, it)) / 2; thr = 0; how = "no stiffener contact: mid-plane, throw centred (ASSUMPTION)";
            }
            int n[3] = { 0, 0, 0 }, td[3] = { 0, 0, 0 }; n[it] = 1; td[it] = thr;
            row["member_type"] = "PLATE"; row["section_type"] = "PLATE";
            row["thickness"] = Num(r.T); row["height"] = Num(r.H); row["length"] = Num(r.ext[il]);
            row["thickness_axis"] = std::string(1, AX[it]); row["height_axis"] = std::string(1, AX[ih]); row["length_axis"] = std::string(1, AX[il]);
            row["plane_nx"] = Num(n[0]); row["plane_ny"] = Num(n[1]); row["plane_nz"] = Num(n[2]); row["plane_offset"] = Num(mv);
            row["throw_dx"] = Num(td[0]); row["throw_dy"] = Num(td[1]); row["throw_dz"] = Num(td[2]);
            row["u_axis"] = std::string(1, AX[il]); row["u_min"] = Num(C(s.lo, il)); row["u_max"] = Num(C(s.hi, il));
            row["v_axis"] = std::string(1, AX[ih]); row["v_min"] = Num(C(s.lo, ih)); row["v_max"] = Num(C(s.hi, ih));
            row["plane_grid"] = pgrid; row["note"] = how;
            plateBounds.push_back(PlateBounds{ s.name, AX[il], AX[ih], C(s.lo, il), C(s.hi, il), C(s.lo, ih), C(s.hi, ih) });
            out.push_back(std::make_pair(0, row)); continue;
        }
        const StiffInfo& si = sit->second;
        const Section& sec = si.sec;
        int it = sec.it, ih = si.ih;
        double w0 = sec.w0, w1 = sec.w1;
        std::smatch g; bool hasG = std::regex_search(s.name, g, gridRe);
        std::string gref, anchor = "WEB_CENTER"; double wpos = (w0 + w1) / 2;
        if (sec.flangeSide == -1 || sec.flangeSide == 1) { wpos = sec.flangeSide < 0 ? w1 : w0; anchor = "WEB_FACE"; }
        if (hasG) {
            auto git = grid.find(GridKey{ g[1].str(), it });
            if (git != grid.end()) {
                int idx = std::atoi(g[2].str().c_str());
                double gpos = git->second * idx;
                for (double face : { w0, w1 }) if (std::fabs(face - gpos) < tol) { wpos = face; anchor = "WEB_FACE"; }
                if (std::fabs(wpos - gpos) < tol) {
                    gref = g[1].str() + "." + g[2].str() + "+0";
                    addLine(GL{ AX[it], g[1].str() + "." + g[2].str(), gpos, g[1].str(), idx, git->second, 0.0 });
                }
            }
        }
        double p0[3] = { 0, 0, 0 }, p1[3] = { 0, 0, 0 };
        p0[il] = C(s.lo, il); p1[il] = C(s.hi, il);
        p0[ih] = p1[ih] = si.val; p0[it] = p1[it] = wpos;
        int web[3] = { 0, 0, 0 }; web[ih] = si.free;
        int fl[3] = { 0, 0, 0 };
        if (sec.flangeSide == -1 || sec.flangeSide == 1) fl[it] = sec.flangeSide;
        else if (anchor == "WEB_FACE") fl[it] = std::fabs(wpos - w1) < tol ? -1 : 1;
        const std::string& t = sec.type;
        std::string name;
        if (t == "FB")     name = "FB" + Fmt1(sec.H) + "x" + Fmt1(sec.tw);
        else if (t == "L") name = "L" + Fmt1(sec.H) + "x" + Fmt1(sec.bf) + "x" + Fmt1(sec.tw) + "/" + Fmt1(sec.tf);
        else if (t == "T") name = "T" + Fmt1(sec.H) + "x" + Fmt1(sec.bf) + "x" + Fmt1(sec.tw) + "/" + Fmt1(sec.tf);
        else               name = "HP" + Fmt1(sec.H) + "x" + Fmt1(sec.tw);
        std::string sup = si.p ? si.p->name : std::string("SUPPORT_") + AX[ih] + Fmt1(si.val);
        std::string tmode = "ABSOLUTE", wg, sg, lim = "ABSOLUTE";
        if (si.p && !gref.empty() && plateGrid.count(si.p->name)) {
            tmode = "GRID_INTERSECT"; wg = gref.substr(0, gref.find('+')); sg = plateGrid[si.p->name];
            if (std::fabs(C(s.lo, il) - C(si.p->lo, il)) < tol && std::fabs(C(s.hi, il) - C(si.p->hi, il)) < tol) lim = "PANEL_BOUNDARY";
        }
        std::string note = "support=" + (si.p ? si.p->name : std::string(1, AX[ih]) + " " + (si.free < 0 ? "max" : "min") + " side (ASSUMPTION)");
        if (anchor == "WEB_CENTER") note += "; trace at web centre";
        std::string radii;
        for (size_t i = 0; i < r.radii.size(); ++i) radii += (i ? " " : "") + Fmt1(r.radii[i]);
        row["member_type"] = "STIFFENER"; row["section_type"] = t; row["section"] = name; row["catalog_name"] = "";
        row["thickness"] = Num(sec.tw); row["height"] = Num(sec.H); row["length"] = Num(r.ext[il]);
        row["flange_width"] = t != "FB" ? Num(sec.bf) : "";
        row["flange_thickness"] = (t == "L" || t == "T") ? Num(sec.tf) : "";
        row["fillet_radii"] = radii;
        row["length_axis"] = std::string(1, AX[il]); row["thickness_axis"] = std::string(1, AX[it]); row["height_axis"] = std::string(1, AX[ih]);
        row["p0_x"] = Num(p0[0]); row["p0_y"] = Num(p0[1]); row["p0_z"] = Num(p0[2]);
        row["p1_x"] = Num(p1[0]); row["p1_y"] = Num(p1[1]); row["p1_z"] = Num(p1[2]);
        row["web_dx"] = Num(web[0]); row["web_dy"] = Num(web[1]); row["web_dz"] = Num(web[2]);
        row["flange_dx"] = Num(fl[0]); row["flange_dy"] = Num(fl[1]); row["flange_dz"] = Num(fl[2]);
        row["anchor"] = anchor; row["support_ref"] = sup; row["grid_ref"] = gref; row["trace_mode"] = tmode;
        row["web_grid"] = wg; row["support_grid"] = sg; row["end_limit"] = lim; row["note"] = note;
        out.push_back(std::make_pair(1, row));
    }
    std::stable_sort(out.begin(), out.end(), [](const std::pair<int, ParamRow>& a, const std::pair<int, ParamRow>& b) { return a.first < b.first; });
    for (auto& e : out) rows_.push_back(e.second);

    // ---- plate edges on a grid family become grid lines (python add_boundary_lines) -------
    struct Fam { char axis; double sp, base; };
    std::vector<std::pair<std::string, Fam>> fams;
    for (const GL& l : lines) if (l.sp != 0) {
        bool f = false;
        for (auto& e : fams) if (e.first == l.fam) { e.second = Fam{ l.axis, l.sp, l.base }; f = true; }
        if (!f) fams.push_back(std::make_pair(l.fam, Fam{ l.axis, l.sp, l.base }));
    }
    for (const PlateBounds& pb : plateBounds) {
        struct E { char ax; double lo, hi; } es[2] = { { pb.uAxis, pb.uMin, pb.uMax }, { pb.vAxis, pb.vMin, pb.vMax } };
        for (const E& e : es) for (auto& fe : fams) {
            if (e.ax != fe.second.axis) continue;
            for (double val : { e.lo, e.hi }) {
                double n = (val - fe.second.base) / fe.second.sp;
                if (std::fabs(n - std::round(n)) * fe.second.sp < tol) {
                    int ni = (int)std::lround(n);
                    addLine(GL{ fe.second.axis, fe.first + "." + std::to_string(ni), fe.second.base + ni * fe.second.sp, fe.first, ni, fe.second.sp, fe.second.base });
                }
            }
        }
    }
    std::stable_sort(lines.begin(), lines.end(), [](const GL& a, const GL& b) { return a.axis < b.axis || (a.axis == b.axis && a.pos < b.pos); });
    for (const GL& l : lines) {
        RecognizedGridLine g;
        g.axis = l.axis; g.name = l.name; g.pos = l.pos; g.family = l.fam; g.index = l.idx; g.spacing = l.sp; g.base = l.base;
        auto sm = opt_.srsMap.find(l.name);
        if (sm != opt_.srsMap.end()) g.srsName = sm->second;
        else if (l.sp != 0 && SrsPrefix().count(l.fam)) g.srsName = SrsPrefix().at(l.fam) + "." + std::to_string(l.idx);
        grid_.push_back(g);
    }
}

int SfdBrepRecognizer::CountOf(const std::string& t) const
{
    int n = 0;
    for (const ParamRow& r : rows_) { auto it = r.find("member_type"); if (it != r.end() && it->second == t) ++n; }
    return n;
}

static std::string CsvField(const std::string& v)
{
    if (v.find_first_of(",\"\r\n") == std::string::npos) return v;
    std::string q = "\"";
    for (char c : v) { if (c == '"') q += '"'; q += c; }
    return q + "\"";
}

bool SfdBrepRecognizer::WriteParamsCsv(const std::string& path) const
{
    FILE* fp = std::fopen(path.c_str(), "wb");
    if (!fp) return false;
    const std::vector<std::string>& cols = Columns();
    for (size_t i = 0; i < cols.size(); ++i) std::fprintf(fp, "%s%s", i ? "," : "", cols[i].c_str());
    std::fprintf(fp, "\r\n");                                       // python csv module line terminator
    for (const ParamRow& r : rows_) {
        for (size_t i = 0; i < cols.size(); ++i) {
            auto it = r.find(cols[i]);
            std::fprintf(fp, "%s%s", i ? "," : "", it == r.end() ? "" : CsvField(it->second).c_str());
        }
        std::fprintf(fp, "\r\n");
    }
    std::fclose(fp);
    return true;
}

bool SfdBrepRecognizer::WriteGridCsv(const std::string& path) const
{
    if (grid_.empty()) return false;
    FILE* fp = std::fopen(path.c_str(), "wb");
    if (!fp) return false;
    std::fprintf(fp, "axis,name,position,family,index,spacing,base,srs_name\n");
    std::fprintf(fp, "# srs_name = SFD Space Reference System plane (LONG.n / CROSS.n / DECK.n). Empty -> resolved in CATIA by coordinate, else absolute plane\n");
    for (const RecognizedGridLine& g : grid_)
        std::fprintf(fp, "%c,%s,%s,%s,%d,%s,%s,%s\n", g.axis, g.name.c_str(), Num(g.pos).c_str(), g.family.c_str(), g.index,
                     Num(g.spacing).c_str(), Num(g.base).c_str(), g.srsName.c_str());
    std::fclose(fp);
    return true;
}

} // namespace hwo
