// HWOSfdValidator.cpp
#include "HWOSfdValidator.h"
#include <cstdio>

namespace hwo {

std::string SfdValidator::Check(const MemberRecord& m) const
{
    const double tol = opt_.coordTolerance;
    if (m.type == MemberType::Review)  return "REVIEW member (non-box solid) - manual modelling";
    if (m.type == MemberType::Unknown) return "unknown member_type";
    if (m.thickness <= 0 || m.height <= 0 || m.length <= 0) return "non-positive dimension";

    if (m.type == MemberType::Stiffener) {
        if (m.section.empty()) return "stiffener without section";
        Vec3 t = m.p1 - m.p0;
        double L = t.Norm();
        if (L < tol) return "zero-length trace";
        if (std::fabs(L - m.length) > tol) {
            char b[96]; std::snprintf(b, sizeof b, "trace length %.2f != length %.2f", L, m.length); return b;
        }
        double wn = m.web.Norm();
        if (std::fabs(wn - 1.0) > 1e-6) return "web direction is not a unit vector";
        if (std::fabs(t.Dot(m.web)) / L > 1e-6) return "web direction not perpendicular to trace";
        double fn = m.flange.Norm();
        if (fn > 0) {
            if (std::fabs(fn - 1.0) > 1e-6) return "flange direction is not a unit vector";
            if (std::fabs(m.flange.Dot(t)) / L > 1e-6 || std::fabs(m.flange.Dot(m.web)) > 1e-6)
                return "flange direction not perpendicular to trace/web";
        }
        if ((m.sectionType == "L" || m.sectionType == "T") && (m.flangeWidth <= 0 || m.flangeThickness <= 0))
            return "L/T section without flange dimensions";
        if (m.anchor != "WEB_FACE" && m.anchor != "WEB_CENTER") return "unknown anchor " + m.anchor;
        return "";
    }
    // Plate
    if (std::fabs(m.planeNormal.Norm() - 1.0) > 1e-6) return "plate normal is not a unit vector";
    if (m.uMax - m.uMin < tol || m.vMax - m.vMin < tol) return "degenerate plate contour";
    if (!m.uAxis || !m.vAxis || m.uAxis == m.vAxis) return "invalid contour axes";
    double tn = m.throwDir.Norm();
    if (tn > 0 && std::fabs(std::fabs(m.throwDir.Dot(m.planeNormal)) - 1.0) > 1e-6) return "throw direction not along plate normal";
    return "";
}

} // namespace hwo
