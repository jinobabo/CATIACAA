// cpp_dump.cpp - run the C++ core on every case of cases.txt -> canonical JSON (same layout as js_dump.js)
//   cases.txt : blocks "### <name>" followed by "preset=<key>" or the InputsToText key=value lines
#include "HWOMidCore.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace hwo::mid;
static std::string S(const std::string& s)
{
    std::string r = "\"";
    for (unsigned char c : s) { if (c == '"' || c == '\\') { r += '\\'; r += (char)c; } else if (c == '\n') r += "\\n"; else if (c == '\r') r += "\\r"; else r += (char)c; }
    return r + "\"";
}
static std::string N(double v) { char b[40]; std::snprintf(b, sizeof b, "%.17g", v); return b; }
static std::string P(const Poly& p) { std::string r = "["; for (size_t i = 0; i < p.size(); i++) r += (i ? ",[" : "[") + N(p[i][0]) + "," + N(p[i][1]) + "]"; return r + "]"; }
static std::string Issues(const std::vector<Issue>& v)
{ std::string r = "["; for (size_t i = 0; i < v.size(); i++) r += (i ? "," : "") + std::string("{\"lv\":") + S(v[i].lv) + ",\"msg\":" + S(v[i].msg) + "}"; return r + "]"; }
static std::string PropsJ(const Props& p, bool withTrans)
{
    std::string r = "{\"A\":" + N(p.A) + ",\"NA\":" + N(p.NA) + ",\"I\":" + N(p.I) + ",\"Zd\":" + N(p.Zd) + ",\"Zb\":" + N(p.Zb) + ",\"cn\":" + N(p.cn) + ",\"kd\":" + N(p.kd)
      + ",\"kb\":" + N(p.kb) + ",\"Wd\":" + N(p.Wd) + ",\"Wb\":" + N(p.Wb) + ",\"rd\":" + N(p.rd) + ",\"rb\":" + N(p.rb) + ",\"wLong\":" + N(p.wLong) + ",\"nEl\":" + std::to_string(p.nEl);
    if (withTrans) r += ",\"wTrans\":" + N(p.wTrans);
    return r + "}";
}
static std::string Canon(const Model& M)
{
    if (!M.ok) return "{\"ok\":false,\"issues\":" + Issues(M.issues) + "}";
    std::ostringstream o;
    o << "{\"ok\":true,\"issues\":" << Issues(M.issues) << ",\"FRm\":" << M.FRm << ",\"webFR\":[";
    for (size_t i = 0; i < M.webFR.size(); i++) o << (i ? "," : "") << M.webFR[i];
    o << "],\"frames\":[";
    for (size_t i = 0; i < M.frames.size(); i++) o << (i ? "," : "") << "{\"name\":" << S(M.frames[i].name) << ",\"fr\":" << M.frames[i].fr << ",\"x\":" << N(M.frames[i].x) << ",\"web\":" << (M.frames[i].web ? "true" : "false") << "}";
    o << "],\"plates\":[";
    for (size_t k = 0; k < M.plates.size(); k++) { const Plate& p = M.plates[k];
        o << (k ? "," : "") << "{\"id\":" << S(p.id) << ",\"grp\":" << S(p.grp) << ",\"side\":" << S(p.side) << ",\"label\":" << S(p.label) << ",\"pts\":" << P(p.pts) << ",\"t\":" << N(p.t)
          << ",\"mat\":" << S(p.mat) << ",\"strength\":" << (p.strength ? "true" : "false") << "}"; }
    o << "],\"stiffs\":[";
    for (size_t k = 0; k < M.stiffs.size(); k++) { const StiffSys& s = M.stiffs[k];
        o << (k ? "," : "") << "{\"id\":" << S(s.id) << ",\"plate\":" << S(s.plate) << ",\"prof\":" << S(s.prof) << ",\"list\":[";
        for (size_t i = 0; i < s.list.size(); i++) o << (i ? "," : "") << "{\"y\":" << N(s.list[i].y) << ",\"z\":" << N(s.list[i].z) << ",\"ny\":" << N(s.list[i].ny) << ",\"nz\":" << N(s.list[i].nz) << "}";
        o << "],\"pr\":{\"A\":" << N(s.pr.A) << ",\"e\":" << N(s.pr.e) << ",\"Is\":" << N(s.pr.Is) << ",\"Iw\":" << N(s.pr.Iw) << "},\"t\":" << N(s.t) << "}"; }
    o << "],\"members\":[";
    for (size_t k = 0; k < M.members.size(); k++) { const Member& m = M.members[k];
        o << (k ? "," : "") << "{\"id\":" << S(m.id) << ",\"grp\":" << S(m.grp) << ",\"mtype\":" << S(m.mtype) << ",\"fr\":" << m.fr << ",\"x\":" << N(m.x) << ",\"t\":" << N(m.t)
          << ",\"prof\":" << S(m.prof) << ",\"area\":" << N(m.area) << ",\"vol\":" << (m.hasVol ? N(m.vol) : std::string("null")) << ",\"polys\":[";
        for (size_t i = 0; i < m.polys.size(); i++) { o << (i ? "," : "") << "{\"c\":" << P(m.polys[i].c) << ",\"h\":["; for (size_t j = 0; j < m.polys[i].h.size(); j++) o << (j ? "," : "") << P(m.polys[i].h[j]); o << "]}"; }
        o << "],\"boxes\":[";
        for (size_t i = 0; i < m.boxes.size(); i++) o << (i ? "," : "") << "{\"rect\":" << P(m.boxes[i].rect) << ",\"dx\":" << N(m.boxes[i].dx) << "}";
        o << "]}"; }
    const Geo& g = M.geo;
    o << "],\"props\":" << PropsJ(M.props, true) << ",\"geo\":{\"x0\":" << N(g.x0) << ",\"x1\":" << N(g.x1) << ",\"yIS\":" << N(g.yIS) << ",\"yHS\":" << N(g.yHS) << ",\"zHT\":" << N(g.zHT)
      << ",\"zTL\":" << N(g.zTL) << ",\"girY\":[";
    for (size_t i = 0; i < g.girY.size(); i++) o << (i ? "," : "") << N(g.girY[i]);
    o << "],\"strZ\":["; for (size_t i = 0; i < g.strZ.size(); i++) o << (i ? "," : "") << N(g.strZ[i]);
    o << "]}}";
    return o.str();
}

int main(int argc, char** argv)
{
    if (argc < 3) { std::fprintf(stderr, "usage: cpp_dump cases.txt out.json\n"); return 2; }
    std::ifstream in(argv[1]); std::string line, name, body; std::vector<std::pair<std::string, std::string> > cases;
    while (std::getline(in, line)) {
        if (line.compare(0, 4, "### ") == 0) { if (!name.empty()) cases.push_back({ name, body }); name = line.substr(4); body.clear(); }
        else body += line + "\n";
    }
    if (!name.empty()) cases.push_back({ name, body });
    std::ofstream out(argv[2]); out << "[";
    for (size_t c = 0; c < cases.size(); c++) {
        Inputs I; const std::string& b = cases[c].second;
        if (b.compare(0, 7, "preset=") == 0) { std::string k = b.substr(7); while (!k.empty() && (k.back() == '\n' || k.back() == '\r')) k.pop_back(); I = Preset(k); }
        else { I.sc = AutoScant(I); InputsFromText(b, I); }
        Model M = Build(I);
        out << (c ? "," : "") << "{\"name\":" << S(cases[c].first) << ",\"model\":" << Canon(M);
        if (M.ok) {
            out << ",\"plan\":" << BuildPlanJson(M, "X") << ",\"csv\":" << S(ScantCsv(M));
            AutoSizeResult a = AutoSize(I);
            out << ",\"auto\":{\"ok\":" << (a.ok ? "true" : "false") << ",\"log\":[";
            for (size_t i = 0; i < a.log.size(); i++) out << (i ? "," : "") << "{\"grp\":" << S(a.log[i].grp) << ",\"from\":" << N(a.log[i].from) << ",\"to\":" << N(a.log[i].to) << "}";
            out << "],\"props\":" << (a.model.ok ? PropsJ(a.model.props, true) : std::string("null")) << "}";
        }
        out << "}";
    }
    out << "]";
    return 0;
}
