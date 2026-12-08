// ocx_check_main.cpp - CATIA-free CLI around the core (same RunCheck() as the CAA command -> same 4 files).
//   usage: ocx_check <file.ocx> [outdir]        options: %HWO_OCX_CONFIG%/hwo_ocx_options.txt
#include "HWOOcxRun.h"
#include <iostream>
using namespace hwo::ocx;
int main(int argc, char** argv)
{
    if (argc < 2) { std::cerr << "usage: ocx_check <file> [outdir]\n"; return 2; }
    RunOutput o; bool ok = RunCheck(argv[1], o, argc > 2 ? argv[2] : "");
    std::cout << o.report;
    for (size_t i = 0; i < o.files.size(); i++) std::cout << "file: " << o.files[i] << "\n";
    if (!o.writeErr.empty()) std::cerr << o.writeErr;
    return ok ? 0 : 1;
}
