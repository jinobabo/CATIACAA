// brep_recognize_main.cpp (v05) - offline run of the CATIA-side reader + recognizer
//   brep_recognize <in.brep | in.stp> <out_params.csv> [--support-side max|min] [--srs-map map.csv] [--tol mm] [--dump out.brep]
//   .stp/.step -> hwo::SfdStepReader (same code as the "from STEP file" commands); .brep -> neutral dump
// Writes <out>.csv and <out>_grid.csv exactly like tools/step_to_sfd_params.py.
#include "HWOSfdBrepRecognizer.h"
#include "HWOSfdStepReader.h"
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
using namespace hwo;
int main(int argc, char** argv)
{
    if (argc < 3) { std::printf("usage: brep_recognize in.brep out.csv [--support-side max|min] [--srs-map map.csv] [--tol mm]\n"); return 2; }
    RecognizeOptions o; std::string dump;
    for (int i = 3; i + 1 < argc; i += 2) {
        std::string k = argv[i], v = argv[i + 1];
        if (k == "--support-side") o.supportSide = v;
        else if (k == "--dump") dump = v;
        else if (k == "--tol") o.tol = std::atof(v.c_str());
        else if (k == "--srs-map") {
            std::ifstream in(v.c_str()); std::string line;
            while (std::getline(in, line)) {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (line.empty() || line[0] == '#' || line.compare(0, 9, "grid_name") == 0) continue;
                size_t c = line.find(','); if (c == std::string::npos) continue;
                std::string a = line.substr(0, c), b = line.substr(c + 1); size_t c2 = b.find(','); if (c2 != std::string::npos) b = b.substr(0, c2);
                auto trim = [](std::string s) { while (!s.empty() && s.front() == ' ') s.erase(0, 1); while (!s.empty() && s.back() == ' ') s.pop_back(); return s; };
                o.srsMap[trim(a)] = trim(b);
            }
        }
    }
    std::vector<BrepSolid> solids; std::vector<std::string> err;
    std::string in = argv[1], ext = in.substr(in.find_last_of('.') + 1);
    for (char& c : ext) c = (char)std::tolower((unsigned char)c);
    bool ok = (ext == "stp" || ext == "step") ? SfdStepReader().Read(in, solids, err) : BrepRead(in, solids, err);
    for (auto& e : err) std::printf("%s %s\n", ok ? "INFO" : "ERR", e.c_str());
    if (!ok) return 1;
    if (!dump.empty()) BrepWrite(dump, solids);
    SfdBrepRecognizer rec(o);
    rec.Run(solids);
    std::string out = argv[2];
    rec.WriteParamsCsv(out);
    if (rec.WriteGridCsv(out.substr(0, out.size() - 4) + "_grid.csv")) std::printf("grid -> %s_grid.csv\n", out.substr(0, out.size() - 4).c_str());
    std::printf("solids %d : PLATE %d  STIFFENER %d  REVIEW %d\n", (int)solids.size(), rec.CountOf("PLATE"), rec.CountOf("STIFFENER"), rec.CountOf("REVIEW"));
    for (const ParamRow& r : rec.Rows())
        std::printf("%-34s %-9s %-26s %-10s %s\n", r.at("member_id").c_str(), r.at("member_type").c_str(),
                    r.count("section") ? r.at("section").c_str() : "", r.count("anchor") ? r.at("anchor").c_str() : "",
                    r.count("support_ref") ? r.at("support_ref").c_str() : "");
    return 0;
}
