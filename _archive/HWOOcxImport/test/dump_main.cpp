// dump_main.cpp - per-object dump of the C++ reader, compared with ref_dump.py (independent ElementTree reader).
#include "HWOOcxReader.h"
#include <cstdio>
using namespace hwo::ocx;
int main(int argc, char** argv)
{
    if (argc < 2) return 2;
    OcxModel m; bool ok = ReadOcxFile(argv[1], m);
    std::printf("#counts panels=%zu plates=%d brackets=%d stiffeners=%d edges=%d seams=%d holes=%d materials=%zu sections=%zu holedefs=%zu refplanes=%zu refs=%zu ok=%d\n",
        m.panels.size(), m.Count(kPlate), m.Count(kBracket), m.Count(kStiffener), m.Count(kEdge), m.Count(kSeam), m.Count(kHole),
        m.materials.size(), m.sections.size(), m.holes.size(), m.refPlanes.size(), m.refs.size(), ok ? 1 : 0);
    for (size_t p = 0; p < m.panels.size(); p++) std::printf("P\t%s\t%s\t%s\t%s\t%zu\n", m.panels[p].id.c_str(), m.panels[p].name.c_str(), m.panels[p].desc.c_str(), m.panels[p].tight.c_str(), m.panels[p].objs.size());
    for (size_t i = 0; i < m.objs.size(); i++) {
        const OcxObj& o = m.objs[i];
        std::printf("O\t%s\t%s\t%s\t%s\t%zu\t%.4f\t%s\t%s\t%s\t%.6f\t%.3f", KindName(o.kind), o.id.c_str(), o.name.c_str(), o.panel >= 0 ? m.panels[o.panel].name.c_str() : "",
            o.pts.size(), o.thk, o.matRef.c_str(), o.secRef.c_str(), o.holeRef.c_str(), o.netArea, o.weight);
        if (!o.pts.empty()) std::printf("\t%.3f,%.3f,%.3f\t%.3f,%.3f,%.3f", o.pts.front().x, o.pts.front().y, o.pts.front().z, o.pts.back().x, o.pts.back().y, o.pts.back().z);
        else std::printf("\t\t");
        if (o.hasTransform) std::printf("\t%.3f,%.3f,%.3f", o.origin.x, o.origin.y, o.origin.z); else std::printf("\t");
        std::printf("\n");
    }
    return ok ? 0 : 1;
}
