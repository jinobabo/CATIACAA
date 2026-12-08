// HWOOcxSfdBuilder.cpp - v02..v05 (v03: brackets, knuckle facets; v04: edge notches in the outline; v05: openings = SFD Openings on the panel) (CAA calls: HWOOcxSfdBridge = HWOStairBridge of the R2026x HWOStairGen build)
#include "HWOOcxSfdBuilder.h"
#include "HWOOcxSfdBridge.h"
#include "CATStrUseOrientation.h"
#include "CATUnicodeString.h"
#include <cmath>
#include <cstdio>
#include <map>
#include <sstream>

using namespace hwo::ocx;

static CATUnicodeString U(const std::string& s) { CATUnicodeString u; u.BuildFromUTF8(s.c_str(), s.size()); return u; }
static std::string S(const CATUnicodeString& u) { return std::string(u.ConvertToChar()); }    // ASCII diagnostics only

// global axis -> SFD orientation  [C] enum CATStrOrientation (same as HWOStairBuilderCAA::AxisOrientation)
static CATStrOrientation AxisOrientation(double x, double y, double z)
{
    const double t = 0.999;
    if (x > t) return StrGlobalOrientation_Xp;  if (x < -t) return StrGlobalOrientation_Xm;
    if (y > t) return StrGlobalOrientation_Yp;  if (y < -t) return StrGlobalOrientation_Ym;
    if (z > t) return StrGlobalOrientation_Zp;  if (z < -t) return StrGlobalOrientation_Zm;
    return StrUnknownOrientation;
}

bool HWOOcxSfdBuilder::ActivePartOk(std::string& oMsg)
{
    HWOOcxSfdContext ctx; CATUnicodeString m;
    HRESULT hr = HWOOcxSfdBridge::InitFromActivePart(ctx, m);
    oMsg = S(m); return SUCCEEDED(hr);
}

// convex test in the support plane (planes mode)
static bool Convex(const std::vector<Vec3>& p, double nx, double ny, double nz)
{
    int sgn = 0; size_t n = p.size();
    for (size_t i = 0; i < n; i++) {
        const Vec3& a = p[i]; const Vec3& b = p[(i + 1) % n]; const Vec3& c = p[(i + 2) % n];
        double ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z, vx = c.x - b.x, vy = c.y - b.y, vz = c.z - b.z;
        double cr = (uy * vz - uz * vy) * nx + (uz * vx - ux * vz) * ny + (ux * vy - uy * vx) * nz;
        if (std::fabs(cr) < 1e-6) continue; int s = cr > 0 ? 1 : -1; if (!sgn) sgn = s; else if (s != sgn) return false;
    }
    return true;
}

std::string HWOOcxSfdBuilder::Execute(const SfdPlan& plan, const SfdOptions& opt, const std::string& limitMode,
                                      bool deletePrevious, std::vector<HWOOcxPlateResult>& out, int& oDeleted)
{
    out.clear(); oDeleted = 0;
    HWOOcxSfdContext ctx; CATUnicodeString msg;
    if (FAILED(HWOOcxSfdBridge::InitFromActivePart(ctx, msg))) return S(msg);
    if (deletePrevious) {                                                  // regeneration: same prefix + same set name
        int n1 = 0, n2 = 0;
        HWOOcxSfdBridge::DeleteByPrefix(ctx, U(opt.prefix), U(plan.setName), n1);
        HWOOcxSfdBridge::DeleteSetByName(ctx, U(plan.setName), n2);
        oDeleted = n1 + n2;
    }
    ctx.created.RemoveAll();
    CATIMmiMechanicalFeature_var spNone, set, ref;
    if (FAILED(HWOOcxSfdBridge::CreateSet(ctx, spNone, U(plan.setName), set))) return "geometrical set " + plan.setName + " 생성 실패";
    if (FAILED(HWOOcxSfdBridge::CreateSet(ctx, set, U(plan.setName + "_REF"), ref))) return "reference set 생성 실패";

    std::vector<CATIMmiMechanicalFeature_var> planes(plan.planes.size());
    std::vector<int> planeTried(plan.planes.size(), 0);
    std::map<std::string, CATIMmiMechanicalFeature_var> edgePlanes; int nEdge = 0;
    int openMode = 0;                                                                    // v05: 0 = try OutputProfile then 3DObject
    for (size_t i = 0; i < plan.plates.size(); i++) {
        const PlatePlan& p = plan.plates[i]; const PlanePlan& q = plan.planes[p.plane];
        HWOOcxPlateResult r; r.sfdName = p.sfdName; r.ocxName = p.ocxName; r.status = "FAIL";
        // support plane (shared, created once; not rolled back with a failed plate)
        if (!planeTried[p.plane]) {
            planeTried[p.plane] = 1;
            if (FAILED(HWOOcxSfdBridge::CreatePlane(ctx, ref, q.a, q.b, q.c, q.d, U(q.name), planes[p.plane]))) planes[p.plane] = NULL_var;
        }
        if (!planes[p.plane]) { r.step = "CreatePlane(" + q.name + ")"; out.push_back(r); continue; }
        int mark = ctx.created.Size();
        CATListValCATIMmiMechanicalFeature_var limits;
        std::vector<double> xyz; for (size_t k = 0; k < p.contour.size(); k++) { xyz.push_back(p.contour[k].x); xyz.push_back(p.contour[k].y); xyz.push_back(p.contour[k].z); }
        HWOOcxSfdPanelSpec s;
        s.name = U(p.sfdName); s.category = U(p.category); s.thicknessMm = p.thk; s.material = U(p.material);
        s.throwOrientation = opt.throwSign > 0 ? AxisOrientation(q.a, q.b, q.c) : opt.throwSign < 0 ? AxisOrientation(-q.a, -q.b, -q.c) : StrUnknownOrientation;
        std::string holeWarn;
        CATIMmiMechanicalFeature_var panel;
        if (limitMode == "planes") {
            if (!Convex(p.contour, q.a, q.b, q.c)) { r.step = "limitMode=planes"; r.msg = "오목한 외곽 — planes 모드 불가 (contour 모드 사용)"; out.push_back(r); continue; }
            bool ok = true;
            for (size_t k = 0; k < p.contour.size() && ok; k++) {
                const Vec3& a = p.contour[k]; const Vec3& b = p.contour[(k + 1) % p.contour.size()];
                double ex = b.x - a.x, ey = b.y - a.y, ez = b.z - a.z;                       // e x n = in-plane edge normal
                double nx = ey * q.c - ez * q.b, ny = ez * q.a - ex * q.c, nz = ex * q.b - ey * q.a, l = std::sqrt(nx * nx + ny * ny + nz * nz);
                if (l < 1e-9) continue; nx /= l; ny /= l; nz /= l; double d = nx * a.x + ny * a.y + nz * a.z;
                double sg = std::fabs(nx) > 1e-9 ? nx : std::fabs(ny) > 1e-9 ? ny : nz; if (sg < 0) { nx = -nx; ny = -ny; nz = -nz; d = -d; }
                char key[128]; std::snprintf(key, sizeof key, "%.4f/%.4f/%.4f/%.1f", nx, ny, nz, d);
                CATIMmiMechanicalFeature_var lp = edgePlanes[key];
                if (!lp) { char nm[64]; std::snprintf(nm, sizeof nm, "%sEL_%04d", opt.prefix.c_str(), ++nEdge);
                    if (FAILED(HWOOcxSfdBridge::CreatePlane(ctx, ref, nx, ny, nz, d, U(nm), lp))) { ok = false; break; } edgePlanes[key] = lp; }
                limits.Append(lp);
            }
            if (!ok) { r.step = "CreatePlane(edge)"; out.push_back(r); continue; }
            mark = ctx.created.Size();                                                    // edge planes are shared: keep them
            if (FAILED(HWOOcxSfdBridge::CreatePanel(ctx, set, planes[p.plane], limits, s, panel))) {
                r.step = S(ctx.lastStep); HWOOcxSfdBridge::RollbackFrom(ctx, mark); out.push_back(r); continue; }
        } else {
            // v05: the panel limit is the outline only (v04 run: a sketch with hole loops fails at PlatesMngt::Run on every plate)
            CATListValCATIMmiMechanicalFeature_var lim;
            CATIMmiMechanicalFeature_var sketch; CATUnicodeString step;
            if (FAILED(HWOOcxSfdBridge::CreateContourSketch(ctx, ref, planes[p.plane], &xyz[0], (int)p.contour.size(), U(p.sfdName + "_CTR"), sketch, &step)) || !sketch) {
                r.step = "ContourSketch:" + S(step); HWOOcxSfdBridge::RollbackFrom(ctx, mark); out.push_back(r); continue; }
            lim.Append(sketch);
            if (FAILED(HWOOcxSfdBridge::CreatePanel(ctx, set, planes[p.plane], lim, s, panel))) {
                r.step = S(ctx.lastStep); HWOOcxSfdBridge::RollbackFrom(ctx, mark); out.push_back(r); continue; }
        }
        std::string panelWarn = S(ctx.lastWarn);
        // v05: openings inside the plate = SFD Openings on the panel, one closed sketch each (edge notches are already in the outline)
        if (!p.holes.empty()) {
            int okO = 0; std::map<std::string, int> fails;
            for (size_t h = 0; h < p.holes.size(); h++) {
                const std::vector<Vec3>& L = p.holes[h].loop; std::vector<double> hx;
                for (size_t k = 0; k < L.size(); k++) { hx.push_back(L[k].x); hx.push_back(L[k].y); hx.push_back(L[k].z); }
                int mk = ctx.created.Size();
                CATIMmiMechanicalFeature_var hs; CATUnicodeString hst;
                char tag[32]; std::snprintf(tag, sizeof tag, "_O%02d", (int)h + 1);
                if (FAILED(HWOOcxSfdBridge::CreateContourSketch(ctx, ref, planes[p.plane], &hx[0], (int)L.size(), U(p.sfdName + tag), hs, &hst)) || !hs) {
                    fails["OpeningSketch:" + S(hst)]++; HWOOcxSfdBridge::RollbackFrom(ctx, mk); continue; }
                int used = 0; CATUnicodeString ost;
                if (FAILED(HWOOcxSfdBridge::CreatePlateOpening(ctx, panel, planes[p.plane], hs, openMode, used, ost))) {
                    fails[S(ost)]++; HWOOcxSfdBridge::RollbackFrom(ctx, mk); continue; }
                if (!openMode) openMode = used;                                          // keep the mode that worked for the rest of the run
                okO++;
            }
            if (okO) { CATBaseUnknown_var spPan = panel; HWOOcxSfdBridge::Update(ctx, spPan); }
            r.openingsOk = okO; r.openingsFail = (int)p.holes.size() - okO;
            if (r.openingsFail) {
                holeWarn = "Opening " + std::to_string(r.openingsFail) + "/" + std::to_string(p.holes.size()) + "개 실패: ";
                for (std::map<std::string, int>::const_iterator f = fails.begin(); f != fails.end(); ++f) holeWarn += f->first + " x" + std::to_string(f->second) + " ";
            }
        }
        r.step = "";
        std::string w = panelWarn; if (!holeWarn.empty()) w += (w.empty() ? "" : "; ") + holeWarn;
        r.status = w.empty() ? "OK" : "WARN"; r.msg = w;
        out.push_back(r);
    }
    CATBaseUnknown_var spPart = ctx.spPart;
    if (FAILED(HWOOcxSfdBridge::Update(ctx, spPart))) return "@part update failed (CATIA 업데이트 오류 목록 확인)";   // '@' = created, but update failed
    return "";
}

std::string HWOOcxSfdBuilder::ResultCsv(const SfdPlan& plan, const std::vector<HWOOcxPlateResult>& r)
{
    std::ostringstream s; s << "\xEF\xBB\xBF" << "status,kind,sfd_name,ocx_object,panel,description,category,thickness_mm,material,support_plane,contour_points,openings,openings_created,notches,failed_step,message\n";
    for (size_t i = 0; i < plan.plates.size(); i++) {
        const PlatePlan& p = plan.plates[i]; const HWOOcxPlateResult* q = i < r.size() ? &r[i] : 0;
        char t[32]; std::snprintf(t, sizeof t, "%.1f", p.thk);
        s << (q ? q->status : std::string("PLAN")) << ',' << (p.kind == kBracket ? "Bracket" : p.facet ? "Facet" : "Plate") << ',' << p.sfdName << ',' << p.ocxName << ',' << p.panelName << ",\"" << p.desc << "\"," << p.category << ',' << t << ',' << p.material << ','
          << plan.planes[p.plane].name << ',' << p.contour.size() << ',' << p.holes.size() + p.notches.size() << ',' << (q ? q->openingsOk : 0) << ',' << p.notches.size() << ",\"" << (q ? q->step : "") << "\",\"" << (q ? q->msg : p.note) << "\"\n";
    }
    for (size_t i = 0; i < plan.skipped.size(); i++) s << "SKIP,,," << plan.skipped[i].name << ",,,,,,,,,,,,\"" << plan.skipped[i].reason << "\"\n";
    for (size_t i = 0; i < plan.holeSkipped.size(); i++) s << "SKIP_OPENING,Opening,," << plan.holeSkipped[i].name << ",,,,,,,,,,,,\"" << plan.holeSkipped[i].reason << "\"\n";
    return s.str();
}
