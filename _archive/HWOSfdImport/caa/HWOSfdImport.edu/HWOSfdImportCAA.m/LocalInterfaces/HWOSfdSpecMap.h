// HWOSfdSpecMap.h (v04) - MemberRecord -> CAA spec mapping shared by the SFD and SDD builders
#ifndef HWOSfdSpecMap_H
#define HWOSfdSpecMap_H
#include "HWOSfdTypes.h"
#include "HWOSfdApiBridge.h"
#include <string>
#include <cstdio>
#include <cmath>

namespace hwomap {
inline CATUnicodeString U(const std::string& s) { return CATUnicodeString(s.c_str()); }
inline int AxisIdx(char a) { return a == 'X' ? 0 : (a == 'Y' ? 1 : (a == 'Z' ? 2 : -1)); }
inline std::string Hr(HRESULT hr, const char* what)
{
    char b[160]; std::snprintf(b, sizeof b, "%s failed (hr=0x%08lX)", what, (unsigned long)hr); return b;
}
// unit axis vector -> global orientation keyword (CATStrOrientation [C])
inline CATStrOrientation Global(const hwo::Vec3& v)
{
    if (v.x >  0.5) return StrGlobalOrientation_Xp;
    if (v.x < -0.5) return StrGlobalOrientation_Xm;
    if (v.y >  0.5) return StrGlobalOrientation_Yp;
    if (v.y < -0.5) return StrGlobalOrientation_Ym;
    if (v.z >  0.5) return StrGlobalOrientation_Zp;
    if (v.z < -0.5) return StrGlobalOrientation_Zm;
    return StrUnknownOrientation;
}
inline HWOSfdStiffenerSpec StiffSpec(const hwo::MemberRecord& m, const hwo::ImportOptions& o)
{
    HWOSfdStiffenerSpec sp;
    sp.name = U(m.memberId);
    sp.sectionName = U(m.catalogName.empty() ? m.section : m.catalogName);
    if (m.anchor == "WEB_FACE") {
        double side = m.flange.x + m.flange.y + m.flange.z;          // material side along the web normal axis
        sp.anchorPoint = U(side < 0 ? o.anchorWebFaceNeg : o.anchorWebFacePos);   // [E] confirm left/right on 1st run
    } else sp.anchorPoint = "catStrWebCenter";
    sp.webOrientation = Global(m.web);
    sp.flangeOrientation = (m.sectionType == "FB") ? StrUnknownOrientation : Global(m.flange);
    sp.material = U(m.material);
    return sp;
}
inline int PlaneAxis(const hwo::PlaneDef& p) { return std::fabs(p.normal.x) > 0.5 ? 0 : (std::fabs(p.normal.y) > 0.5 ? 1 : 2); }
inline double PlaneValue(const hwo::PlaneDef& p)
{
    int ai = PlaneAxis(p); return (ai == 0 ? p.normal.x : ai == 1 ? p.normal.y : p.normal.z) * p.offset;
}
inline CATStrOrientation ThrowOf(const hwo::MemberRecord& m)
{
    double tn = m.throwDir.Dot(m.planeNormal);
    return tn > 0.5 ? StrSameOrientation : (tn < -0.5 ? StrInvertOrientation : StrUnknownOrientation);  // [E] vs support normal
}
} // namespace hwomap
#endif
