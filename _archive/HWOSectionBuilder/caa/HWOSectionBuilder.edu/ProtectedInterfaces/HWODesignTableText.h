// HWODesignTableText.h — v01
// Reads the tab-separated Design Table text DT_HWO_<SHAPE>.txt (first line = column names).
#ifndef HWODesignTableText_H
#define HWODesignTableText_H
#include <map>
#include <string>
#include <vector>

namespace hwo {

class DesignTableText {
public:
    bool Read(const std::string& iPath, std::string& oErr);
    int  RowCount() const { return (int)_rows.size(); }
    const std::vector<std::string>& Columns() const { return _cols; }
    // row i (0-based): numeric cells -> oNum, non-numeric cells -> oText
    bool Row(int i, std::map<std::string, double>& oNum, std::map<std::string, std::string>& oText) const;
    int  FindRow(const std::string& iSectionSize) const;      // by "Section size", -1 if absent
    static std::string ShapeFromFileName(const std::string& iPath);   // DT_HWO_<SHAPE>.txt -> SHAPE
private:
    std::vector<std::string> _cols;
    std::vector<std::vector<std::string> > _rows;
};

} // namespace hwo
#endif
