// HWOSfdParamReader.cpp
#include "HWOSfdParamReader.h"
#include <fstream>
#include <sstream>
#include <map>
#include <cstdlib>

namespace hwo {

static std::vector<std::string> SplitCsv(const std::string& line)
{
    std::vector<std::string> f; std::string cur; bool q = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (q) { if (c == '"') { if (i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; } else q = false; } else cur += c; }
        else if (c == '"') q = true;
        else if (c == ',') { f.push_back(cur); cur.clear(); }
        else if (c != '\r') cur += c;
    }
    f.push_back(cur);
    return f;
}

static MemberType ToType(const std::string& s)
{
    if (s == "STIFFENER") return MemberType::Stiffener;
    if (s == "PLATE")     return MemberType::Plate;
    if (s == "REVIEW")    return MemberType::Review;
    return MemberType::Unknown;
}

bool SfdParamReader::Read(const std::string& path, std::vector<MemberRecord>& out, std::vector<std::string>& errors)
{
    std::ifstream in(path.c_str());
    if (!in) { errors.push_back("cannot open " + path); return false; }
    std::string line;
    if (!std::getline(in, line)) { errors.push_back("empty file"); return false; }
    if (line.size() >= 3 && (unsigned char)line[0] == 0xEF) line = line.substr(3);   // UTF-8 BOM
    std::vector<std::string> hdr = SplitCsv(line);
    std::map<std::string, size_t> col;
    for (size_t i = 0; i < hdr.size(); ++i) col[hdr[i]] = i;
    const char* required[] = { "member_id", "member_type", "thickness", "height", "length" };
    for (const char* r : required)
        if (!col.count(r)) { errors.push_back(std::string("missing column: ") + r); return false; }

    int lineNo = 1;
    while (std::getline(in, line)) {
        ++lineNo;
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> f = SplitCsv(line);
        auto S = [&](const char* k) -> std::string { auto it = col.find(k); return (it != col.end() && it->second < f.size()) ? f[it->second] : std::string(); };
        auto D = [&](const char* k) -> double { std::string v = S(k); return v.empty() ? 0.0 : std::atof(v.c_str()); };
        auto C = [&](const char* k) -> char { std::string v = S(k); return v.empty() ? 0 : v[0]; };

        MemberRecord m;
        m.lineNo = lineNo;
        m.memberId = S("member_id");   m.sourceName = S("source_name");
        m.type = ToType(S("member_type")); m.section = S("section");
        m.sectionType = S("section_type"); m.catalogName = S("catalog_name");
        m.flangeWidth = D("flange_width"); m.flangeThickness = D("flange_thickness"); m.filletRadii = S("fillet_radii");
        m.flange = Vec3(D("flange_dx"), D("flange_dy"), D("flange_dz"));
        m.anchor = S("anchor"); if (m.anchor.empty()) m.anchor = "WEB_CENTER";
        m.throwDir = Vec3(D("throw_dx"), D("throw_dy"), D("throw_dz"));
        m.thickness = D("thickness");  m.height = D("height"); m.length = D("length");
        m.lengthAxis = C("length_axis"); m.thicknessAxis = C("thickness_axis"); m.heightAxis = C("height_axis");
        m.p0 = Vec3(D("p0_x"), D("p0_y"), D("p0_z"));
        m.p1 = Vec3(D("p1_x"), D("p1_y"), D("p1_z"));
        m.web = Vec3(D("web_dx"), D("web_dy"), D("web_dz"));
        m.planeNormal = Vec3(D("plane_nx"), D("plane_ny"), D("plane_nz"));
        m.planeOffset = D("plane_offset");
        m.uAxis = C("u_axis"); m.uMin = D("u_min"); m.uMax = D("u_max");
        m.vAxis = C("v_axis"); m.vMin = D("v_min"); m.vMax = D("v_max");
        m.supportRef = S("support_ref"); m.gridRef = S("grid_ref");
        m.material = S("material"); m.grade = S("grade"); m.status = S("status"); m.note = S("note");
        m.planeGrid = S("plane_grid"); m.traceMode = S("trace_mode"); if (m.traceMode.empty()) m.traceMode = "ABSOLUTE";
        m.webGrid = S("web_grid"); m.supportGrid = S("support_grid");
        m.endLimit = S("end_limit"); if (m.endLimit.empty()) m.endLimit = "ABSOLUTE";
        if (m.memberId.empty()) { errors.push_back("line " + std::to_string(lineNo) + ": empty member_id"); continue; }
        out.push_back(m);
    }
    return true;
}

} // namespace hwo
