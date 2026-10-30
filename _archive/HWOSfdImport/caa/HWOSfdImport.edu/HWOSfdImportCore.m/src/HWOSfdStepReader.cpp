// =====================================================================
// HWOSfdStepReader.cpp  -  v05
// Line-by-line port of Step / load_solids in tools/step_to_sfd_params.py (v03).
// Offline parity: test/step_parity.sh (C++ dump == Python dump, same CSV).
// =====================================================================
#include "HWOSfdStepReader.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>

namespace hwo {

namespace {

const double PI = 3.14159265358979323846;
typedef std::vector<std::vector<double>> M4;

M4 Identity() { return { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 } }; }
M4 Mul(const M4& A, const M4& B)
{
    M4 C(4, std::vector<double>(4, 0.0));
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) { double s = 0; for (int k = 0; k < 4; ++k) s += A[i][k] * B[k][j]; C[i][j] = s; }
    return C;
}
M4 InvRigid(const M4& M)
{
    double R[3][3]; for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) R[i][j] = M[j][i];
    double t[3] = { M[0][3], M[1][3], M[2][3] }, ti[3];
    for (int i = 0; i < 3; ++i) ti[i] = -(R[i][0] * t[0] + R[i][1] * t[1] + R[i][2] * t[2]);
    return { { R[0][0], R[0][1], R[0][2], ti[0] }, { R[1][0], R[1][1], R[1][2], ti[1] }, { R[2][0], R[2][1], R[2][2], ti[2] }, { 0, 0, 0, 1 } };
}
Vec3 Xf(const M4& M, const Vec3& p) { return Vec3(M[0][0] * p.x + M[0][1] * p.y + M[0][2] * p.z + M[0][3], M[1][0] * p.x + M[1][1] * p.y + M[1][2] * p.z + M[1][3], M[2][0] * p.x + M[2][1] * p.y + M[2][2] * p.z + M[2][3]); }
Vec3 Xv(const M4& M, const Vec3& v) { return Vec3(M[0][0] * v.x + M[0][1] * v.y + M[0][2] * v.z, M[1][0] * v.x + M[1][1] * v.y + M[1][2] * v.z, M[2][0] * v.x + M[2][1] * v.y + M[2][2] * v.z); }
Vec3 Unit(const Vec3& a) { double n = a.Norm(); return Vec3(a.x / n, a.y / n, a.z / n); }
Vec3 Cross(const Vec3& a, const Vec3& b) { return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
double PyMod(double a, double m) { double r = std::fmod(a, m); if (r < 0) r += m; return r; }

bool EndsWithT(const std::string& s)
{
    size_t e = s.find_last_not_of(" \t\r\n");
    return e != std::string::npos && e >= 3 && s.compare(e - 3, 4, ".T.)") == 0;
}

// ' '.join(text.split())
std::string Collapse(const std::string& s)
{
    std::string o; bool sp = false;
    for (char c : s) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v') { sp = !o.empty(); continue; }
        if (sp) { o += ' '; sp = false; }
        o += c;
    }
    return o;
}

class Ent {
public:
    explicit Ent(const std::map<long, std::string>& E) : E_(E) {}
    bool Has(long i) const { return E_.count(i) != 0; }
    const std::string& S(long i) const { static const std::string empty; auto it = E_.find(i); return it == E_.end() ? empty : it->second; }
    std::string T(long i) const        // re.match(r'\(?\s*([A-Z_0-9]+)')
    {
        const std::string& s = S(i); size_t k = 0;
        if (k < s.size() && s[k] == '(') ++k;
        while (k < s.size() && std::isspace((unsigned char)s[k])) ++k;
        size_t b = k;
        while (k < s.size() && (std::isupper((unsigned char)s[k]) || std::isdigit((unsigned char)s[k]) || s[k] == '_')) ++k;
        return s.substr(b, k - b);
    }
    std::vector<long> R(long i) const  // re.findall(r'#(\d+)')
    {
        std::vector<long> out; const std::string& s = S(i);
        for (size_t k = 0; k < s.size(); ++k)
            if (s[k] == '#' && k + 1 < s.size() && std::isdigit((unsigned char)s[k + 1])) {
                size_t e = k + 1; while (e < s.size() && std::isdigit((unsigned char)s[e])) ++e;
                out.push_back(std::atol(s.substr(k + 1, e - k - 1).c_str())); k = e - 1;
            }
        return out;
    }
    std::string Name(long i) const     // re.search(r"\(\s*'([^']*)'")
    {
        const std::string& s = S(i);
        for (size_t k = 0; k < s.size(); ++k) {
            if (s[k] != '(') continue;
            size_t j = k + 1; while (j < s.size() && std::isspace((unsigned char)s[j])) ++j;
            if (j < s.size() && s[j] == '\'') { size_t e = s.find('\'', j + 1); if (e != std::string::npos) return s.substr(j + 1, e - j - 1); }
        }
        return "";
    }
    double LastReal(long i) const      // r'([-\d.E+]+)\s*\)\s*$'
    {
        const std::string& s = S(i);
        size_t e = s.find_last_not_of(" \t"); if (e == std::string::npos || s[e] != ')') return 0;
        size_t k = e; while (k > 0 && std::isspace((unsigned char)s[k - 1])) --k;
        size_t end = k;
        while (k > 0 && (std::isdigit((unsigned char)s[k - 1]) || s[k - 1] == '-' || s[k - 1] == '.' || s[k - 1] == 'E' || s[k - 1] == '+')) --k;
        return std::strtod(s.substr(k, end - k).c_str(), NULL);
    }
    Vec3 Coords(long i) const          // last '(...)' group inside the outer parentheses
    {
        const std::string& s = S(i);
        size_t a = s.find('('), b = s.rfind(')');
        if (a == std::string::npos || b == std::string::npos || b <= a) return Vec3();
        std::string inner = s.substr(a + 1, b - a - 1);
        std::string last; bool found = false;
        for (size_t k = 0; k < inner.size(); ++k) if (inner[k] == '(') {
            size_t e = k + 1; while (e < inner.size() && inner[e] != '(' && inner[e] != ')') ++e;
            if (e < inner.size() && inner[e] == ')') { last = inner.substr(k + 1, e - k - 1); found = true; }
        }
        if (!found) return Vec3();
        double v[3] = { 0, 0, 0 }; int n = 0; std::stringstream ss(last); std::string tok;
        while (std::getline(ss, tok, ',') && n < 3) v[n++] = std::strtod(tok.c_str(), NULL);
        return Vec3(v[0], v[1], v[2]);
    }
    M4 Ax2(long i) const
    {
        std::vector<long> r = R(i);
        Vec3 o = r.size() > 0 ? Coords(r[0]) : Vec3();
        Vec3 z = r.size() > 1 ? Unit(Coords(r[1])) : Vec3(0, 0, 1);
        Vec3 x = r.size() > 2 ? Unit(Coords(r[2])) : (std::fabs(z.x) < 0.9 ? Vec3(1, 0, 0) : Vec3(0, 1, 0));
        x = Unit(x - z * x.Dot(z)); Vec3 y = Cross(z, x);
        return { { x.x, y.x, z.x, o.x }, { x.y, y.y, z.y, o.y }, { x.z, y.z, z.z, o.z }, { 0, 0, 0, 1 } };
    }
    Vec3 Vtx(long i) const { std::vector<long> r = R(i); return r.empty() ? Vec3() : Coords(r[0]); }
private:
    const std::map<long, std::string>& E_;
};

} // namespace

bool SfdStepReader::Read(const std::string& path, std::vector<BrepSolid>& solids, std::vector<std::string>& messages)
{
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) { messages.push_back("cannot open " + path); return false; }
    std::stringstream ss; ss << in.rdbuf();
    return ReadText(ss.str(), solids, messages);
}

bool SfdStepReader::ReadText(const std::string& txt, std::vector<BrepSolid>& solids, std::vector<std::string>& messages)
{
    E_.clear(); nbSurfaceModels_ = 0;
    size_t d = txt.find("DATA;");
    if (d == std::string::npos) { messages.push_back("no DATA section (not a STEP Part 21 file)"); return false; }
    header_ = txt.substr(0, d);
    // ---- entities: '#id = body ;' (';' outside quoted strings ends the record) -----------
    size_t k = d + 5, n = txt.size();
    while (k < n) {
        while (k < n && txt[k] != '#') { if (txt.compare(k, 6, "ENDSEC") == 0) { k = n; break; } ++k; }
        if (k >= n) break;
        size_t j = k + 1; while (j < n && std::isdigit((unsigned char)txt[j])) ++j;
        if (j == k + 1) { ++k; continue; }
        long id = std::atol(txt.substr(k + 1, j - k - 1).c_str());
        while (j < n && std::isspace((unsigned char)txt[j])) ++j;
        if (j >= n || txt[j] != '=') { k = j; continue; }
        ++j;
        size_t b = j; bool q = false;
        while (j < n) {
            char c = txt[j];
            if (q) { if (c == '\'') { if (j + 1 < n && txt[j + 1] == '\'') ++j; else q = false; } }
            else if (c == '\'') q = true;
            else if (c == ';') break;
            ++j;
        }
        E_[id] = Collapse(txt.substr(b, j - b));
        k = j + 1;
    }
    Ent S(E_);

    // ---- assembly placements -------------------------------------------------------------
    std::map<long, std::pair<long, M4>> parent;
    for (auto& kv : E_) {
        if (kv.second.find("REPRESENTATION_RELATIONSHIP_WITH_TRANSFORMATION") == std::string::npos) continue;
        std::vector<long> r = S.R(kv.first);
        if (r.size() < 3) continue;
        long child = r[0], par = r[1], idt = r[2];
        if (S.T(idt) != "ITEM_DEFINED_TRANSFORMATION") continue;
        std::vector<long> ab = S.R(idt);
        if (ab.size() < 2) continue;
        parent[child] = std::make_pair(par, Mul(S.Ax2(ab[1]), InvRigid(S.Ax2(ab[0]))));
    }
    auto toGlobal = [&](long rep) {
        M4 M = Identity(); std::set<long> seen;
        while (parent.count(rep) && !seen.count(rep)) { seen.insert(rep); auto& p = parent[rep]; M = Mul(p.second, M); rep = p.first; }
        return M;
    };
    std::map<long, long> repOf; std::map<long, std::string> prodOfRep;
    for (auto& kv : E_) {
        long i = kv.first; std::string tt = S.T(i);
        if (tt == "SHELL_BASED_SURFACE_MODEL") ++nbSurfaceModels_;
        if (tt.size() >= 20 && tt.compare(tt.size() - 20, 20, "SHAPE_REPRESENTATION") == 0 && tt.find("RELATIONSHIP") == std::string::npos)
            for (long r : S.R(i)) if (S.Has(r) && S.T(r) == "MANIFOLD_SOLID_BREP") repOf[r] = i;
        if (tt == "SHAPE_DEFINITION_REPRESENTATION") {
            std::vector<long> r = S.R(i); if (r.size() < 2) continue;
            std::vector<long> pdsR = S.R(r[0]); if (pdsR.empty()) continue;
            long pd = pdsR[0];
            if (S.Has(pd) && S.T(pd) == "PRODUCT_DEFINITION") {
                std::vector<long> pr = S.R(pd); if (pr.empty()) continue;
                std::vector<long> fr = S.R(pr[0]); if (fr.empty()) continue;
                prodOfRep[r[1]] = S.Name(fr[0]);
            }
        }
    }
    // ---- solids (sorted by entity id) --------------------------------------------------------
    for (auto& kv : E_) {
        long sid = kv.first;
        if (S.T(sid) != "MANIFOLD_SOLID_BREP") continue;
        long rep = repOf.count(sid) ? repOf[sid] : 0;
        M4 M = rep ? toGlobal(rep) : Identity();
        BrepSolid solid;
        std::vector<long> sr = S.R(sid); if (sr.empty()) continue;
        for (long f : S.R(sr[0])) {
            std::vector<long> fr = S.R(f); if (fr.empty()) continue;
            long surf = fr.back(); std::string st = S.T(surf);
            BrepFace face;
            face.kind = st == "PLANE" ? BrepSurfKind::Plane : (st == "CYLINDRICAL_SURFACE" ? BrepSurfKind::Cylinder : BrepSurfKind::Other);
            for (size_t bi = 0; bi + 1 < fr.size(); ++bi) {
                long b = fr[bi];
                bool bori = EndsWithT(S.S(b));
                std::vector<Vec3> pts;
                std::vector<long> br = S.R(b); if (br.empty()) continue;
                for (long oe : S.R(br[0])) {
                    bool ori = EndsWithT(S.S(oe));
                    std::vector<long> oer = S.R(oe); if (oer.empty()) continue;
                    long ec = oer.back(); std::vector<long> e = S.R(ec); if (e.size() < 3) continue;
                    Vec3 v1 = S.Vtx(e[0]), v2 = S.Vtx(e[1]); long cur = e[2];
                    bool same = EndsWithT(S.S(ec));
                    Vec3 a = ori ? v1 : v2, b2 = ori ? v2 : v1;
                    pts.push_back(a);
                    if (S.T(cur) == "CIRCLE") {
                        M4 A = S.Ax2(S.R(cur)[0]); double rad = S.LastReal(cur);
                        Vec3 c(A[0][3], A[1][3], A[2][3]), ux(A[0][0], A[1][0], A[2][0]), uy(A[0][1], A[1][1], A[2][1]);
                        auto ang = [&](const Vec3& p) { return std::atan2((p - c).Dot(uy), (p - c).Dot(ux)); };
                        double t0 = ang(a), t1 = ang(b2);
                        bool ccw = (same == ori);
                        double dd = ccw ? PyMod(t1 - t0, 2 * PI) : -PyMod(t0 - t1, 2 * PI);
                        if (std::fabs(dd) < 1e-9) dd = ccw ? 2 * PI : -2 * PI;
                        int ns = std::max(2, (int)(std::fabs(dd) / (PI / 18)));
                        for (int s = 1; s < ns; ++s) {
                            double tt = t0 + dd * s / ns;
                            pts.push_back(c + ux * (rad * std::cos(tt)) + uy * (rad * std::sin(tt)));
                        }
                    }
                }
                if (!bori) std::reverse(pts.begin(), pts.end());
                for (Vec3& p : pts) p = Xf(M, p);
                face.loops.push_back(pts);
            }
            if (face.kind == BrepSurfKind::Cylinder) {
                M4 A = S.Ax2(S.R(surf)[0]); face.radius = S.LastReal(surf);
                face.axis = Unit(Xv(M, Vec3(A[0][2], A[1][2], A[2][2])));
            }
            if (!face.loops.empty()) solid.faces.push_back(face);
        }
        std::string brep = S.Name(sid);
        std::string name = rep && prodOfRep.count(rep) && !prodOfRep[rep].empty() ? prodOfRep[rep] : brep;
        if (name.empty()) name = "SOLID_" + std::to_string(sid);
        solid.name = name; solid.sourceName = brep;
        BrepComputeSolid(solid);
        solids.push_back(solid);
    }
    // unique names (python load_solids): name_001, name_002 ...
    std::map<std::string, int> cnt, seen;
    for (auto& s : solids) cnt[s.name]++;
    for (auto& s : solids) if (cnt[s.name] > 1) { char b[16]; std::snprintf(b, sizeof b, "_%03d", ++seen[s.name]); s.name += b; }
    if (solids.empty() && nbSurfaceModels_)
        messages.push_back(std::to_string(nbSurfaceModels_) + " surface model(s) (SHELL_BASED_SURFACE_MODEL) and no solid: SFD surface export is not supported yet");
    return true;
}

} // namespace hwo
