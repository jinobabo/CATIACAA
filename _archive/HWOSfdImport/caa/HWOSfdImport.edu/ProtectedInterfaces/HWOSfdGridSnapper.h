// HWOSfdGridSnapper.h - grid definition (FR / L / DK ...) and coordinate -> grid reference
// Grid CSV:  axis,name,position[,family,index,spacing,base[,srs_name]]
//   L.14 as family member : Y,L.14,8400,L,14,600,0      (position = base + index*spacing)
//   fixed line            : X,FR45,26100
#ifndef HWOSfdGridSnapper_H
#define HWOSfdGridSnapper_H
#include "HWOSfdTypes.h"
namespace hwo {
struct GridFamily { std::string name; char axis = 0; double spacing = 0, base = 0; };
class GridSnapper {
public:
    bool Load(const std::string& path, std::vector<std::string>& errors);
    bool Empty() const { return lines_.empty(); }
    const GridLine* Find(const std::string& name) const;
    const GridLine* FindAt(char axis, double value, double tol) const;   // grid line at a coordinate
    std::vector<GridFamily> Families() const;
    // "FR45+120" style reference of the nearest grid line on that axis ("" when none)
    std::string Reference(char axis, double value) const;
    bool OnGrid(char axis, double value, double tol) const;
    const std::vector<GridLine>& Lines() const { return lines_; }
private:
    std::vector<GridLine> lines_;
};
}
#endif
