// HWOStairRefGeom.cpp - v02 (see header). Same keys / sign rules as HWOStairBuilderCAA v01 (SFD).
#include "HWOStairRefGeom.h"
#include <cmath>
#include <cstdio>

namespace hwo { namespace stair {

static Vec3 Sub(const Vec3& a, const Vec3& b) { return Vec3(a.x - b.x, a.y - b.y, a.z - b.z); }
static Vec3 Cross(const Vec3& a, const Vec3& b) { return Vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static double Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static Vec3 Unit(const Vec3& a) { double l = std::sqrt(Dot(a, a)); return l > 0 ? Vec3(a.x / l, a.y / l, a.z / l) : a; }

int AxisCode(const Vec3& d)
{
    const double t = 0.999;
    if (d.x > t)  return 1;
    if (d.x < -t) return 2;
    if (d.y > t)  return 3;
    if (d.y < -t) return 4;
    if (d.z > t)  return 5;
    if (d.z < -t) return 6;
    return 0;
}

int RefGeomCache::Point(const Vec3& p, bool& oNew)
{
    char key[96]; std::snprintf(key, sizeof key, "%.2f/%.2f/%.2f", p.x, p.y, p.z);
    std::map<std::string, int>::iterator it = _pkey.find(key);
    if (it != _pkey.end()) { oNew = false; return it->second; }
    RefPoint r; char n[80]; std::snprintf(n, sizeof n, "%s_P%03d", _tag.c_str(), (int)points.size() + 1);
    r.name = n; r.p = p; points.push_back(r);
    oNew = true; return _pkey[key] = (int)points.size() - 1;
}

int RefGeomCache::Plane(double a, double b, double c, double d, bool& oNew)
{
    // canonical sign: first non-zero component positive -> shared planes are created once
    double s = std::fabs(a) > 1e-9 ? a : std::fabs(b) > 1e-9 ? b : c;
    if (s < 0) { a = -a; b = -b; c = -c; d = -d; }
    if (std::fabs(a) < 5e-5) a = 0;
    if (std::fabs(b) < 5e-5) b = 0;
    if (std::fabs(c) < 5e-5) c = 0;
    if (std::fabs(d) < 0.05) d = 0;
    char key[128]; std::snprintf(key, sizeof key, "%.4f/%.4f/%.4f/%.1f", a, b, c, d);
    std::map<std::string, int>::iterator it = _lkey.find(key);
    if (it != _lkey.end()) { oNew = false; return it->second; }
    RefPlane r; char n[80]; std::snprintf(n, sizeof n, "%s_PL%03d", _tag.c_str(), (int)planes.size() + 1);
    r.name = n; r.a = a; r.b = b; r.c = c; r.d = d; planes.push_back(r);
    oNew = true; return _lkey[key] = (int)planes.size() - 1;
}

bool RefGeomCache::Plate(const PlateSpec& p, PlateGeom& g, std::vector<int>& oNew)
{
    oNew.clear(); g.limits.clear();
    if (p.poly.size() < 3) return false;
    Vec3 n(0, 0, 0);                                                    // Newell normal
    for (size_t i = 0; i < p.poly.size(); i++) { const Vec3& a = p.poly[i]; const Vec3& b = p.poly[(i + 1) % p.poly.size()];
        n.x += (a.y - b.y) * (a.z + b.z); n.y += (a.z - b.z) * (a.x + b.x); n.z += (a.x - b.x) * (a.y + b.y); }
    if (Dot(n, n) < 1e-12) return false;
    n = Unit(n); g.normal = n;
    bool isNew = false;
    g.support = Plane(n.x, n.y, n.z, Dot(n, p.poly[0]), isNew); if (isNew) oNew.push_back(g.support);
    for (size_t i = 0; i < p.poly.size(); i++) {                        // one limiting plane per edge, normal to the support
        const Vec3& a = p.poly[i]; const Vec3& b = p.poly[(i + 1) % p.poly.size()];
        Vec3 e = Unit(Cross(Sub(b, a), n));
        int k = Plane(e.x, e.y, e.z, Dot(e, a), isNew); if (isNew) oNew.push_back(k);
        g.limits.push_back(k);
    }
    g.throwAxis = AxisCode(p.throwDir);
    return true;
}

bool PlateFrameOf(const PlateSpec& p, const Vec3& n, PlateFrame& f)
{
    f.uv.clear();
    if (p.poly.size() < 3) return false;
    f.o = p.poly[0];
    Vec3 e = Sub(p.poly[1], p.poly[0]);
    if (Dot(e, e) < 1e-12) return false;
    f.h = Unit(e);
    f.v = Unit(Cross(n, f.h));                                          // h x v = n
    for (size_t i = 0; i < p.poly.size(); i++) {
        Vec3 d = Sub(p.poly[i], f.o);
        f.uv.push_back(Dot(d, f.h)); f.uv.push_back(Dot(d, f.v));
    }
    return true;
}

}}
