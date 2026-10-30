// =====================================================================
// HWOSfdBrepRecognizer.h  -  v05 : B-Rep solids -> SFD parameter rows
// Framework : HWOSfdImport.edu   Module : HWOSfdImportCore.m
// ---------------------------------------------------------------------
// C++ port of tools/step_to_sfd_params.py (v03, verified 8/8 <= 0.002 mm):
//   classification PLATE / FB / L / T / HP / REVIEW, support (plate contact),
//   moulded web face, grid from member names (xxx-L.14), SRS names, boundary grid lines.
// Output = the same CSV columns as the Python tool, so the existing reader /
// planner / builders (v03-v04) run unchanged and the CSV stays as an audit trail.
// =====================================================================
#ifndef HWOSfdBrepRecognizer_H
#define HWOSfdBrepRecognizer_H

#include "HWOSfdBrepTypes.h"
#include <map>
#include <string>
#include <vector>

namespace hwo {

struct RecognizeOptions {
    std::string supportSide = "max";   // stiffener without plate contact: support on max | min side (ASSUMPTION)
    double      fbMaxRatio  = 30.0;    // rectangle H/T above this -> PLATE
    double      fbMaxHeight = 500.0;   // rectangle H above this  -> PLATE
    double      tol         = 0.5;     // mm
    std::map<std::string, std::string> srsMap;   // grid name -> SRS plane (e.g. DECK_Z8500 -> DECK.5)
};

typedef std::map<std::string, std::string> ParamRow;   // column -> text (empty = not set)

struct RecognizedGridLine {
    char        axis = 0;
    std::string name, family, srsName;
    double      pos = 0, spacing = 0, base = 0;
    int         index = 0;
};

class SfdBrepRecognizer {
public:
    explicit SfdBrepRecognizer(const RecognizeOptions& o) : opt_(o) {}
    // solids: faces filled, BrepComputeSolid() applied (done here if lo/hi are unset)
    void Run(std::vector<BrepSolid> solids);

    const std::vector<ParamRow>&           Rows() const { return rows_; }
    const std::vector<RecognizedGridLine>& Grid() const { return grid_; }
    int CountOf(const std::string& memberType) const;

    bool WriteParamsCsv(const std::string& path) const;   // same columns as step_to_sfd_params.py
    bool WriteGridCsv(const std::string& path) const;     // axis,name,position,family,index,spacing,base,srs_name
    static const std::vector<std::string>& Columns();
private:
    RecognizeOptions opt_;
    std::vector<ParamRow> rows_;
    std::vector<RecognizedGridLine> grid_;
};

} // namespace hwo
#endif
