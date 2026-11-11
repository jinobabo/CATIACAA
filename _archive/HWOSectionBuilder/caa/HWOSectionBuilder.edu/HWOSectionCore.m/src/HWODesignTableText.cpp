// HWODesignTableText.cpp — v01
#include "HWODesignTableText.h"
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace hwo {

static std::vector<std::string> SplitTab(const std::string& l)
{
    std::vector<std::string> v; std::string cur;
    for (char ch : l) { if (ch == '\t') { v.push_back(cur); cur.clear(); } else if (ch != '\r' && ch != '\n') cur += ch; }
    v.push_back(cur); return v;
}

bool DesignTableText::Read(const std::string& p, std::string& err)
{
    _cols.clear(); _rows.clear();
    std::ifstream f(p.c_str(), std::ios::binary);
    if (!f) { err = "cannot open " + p; return false; }
    std::string line; bool first = true;
    while (std::getline(f, line)) {
        if (first) { if (line.size() >= 3 && (unsigned char)line[0] == 0xEF) line = line.substr(3); _cols = SplitTab(line); first = false; continue; }
        if (line.find_first_not_of(" \t\r") == std::string::npos) continue;
        std::vector<std::string> r = SplitTab(line); r.resize(_cols.size()); _rows.push_back(r);
    }
    if (_cols.empty()) { err = "empty design table " + p; return false; }
    if (_rows.empty()) { err = "no data row in " + p; return false; }
    return true;
}

bool DesignTableText::Row(int i, std::map<std::string, double>& num, std::map<std::string, std::string>& txt) const
{
    num.clear(); txt.clear();
    if (i < 0 || i >= (int)_rows.size()) return false;
    for (size_t c = 0; c < _cols.size(); ++c) {
        const std::string& s = _rows[i][c];
        if (s.empty()) continue;
        char* end = 0; double v = std::strtod(s.c_str(), &end);
        if (end && *end == 0 && _cols[c] != "Section size" && _cols[c] != "PartNumber") num[_cols[c]] = v;
        else txt[_cols[c]] = s;
    }
    return true;
}

int DesignTableText::FindRow(const std::string& sz) const
{
    for (size_t c = 0; c < _cols.size(); ++c) if (_cols[c] == "Section size")
        for (size_t r = 0; r < _rows.size(); ++r) if (_rows[r][c] == sz) return (int)r;
    return -1;
}

std::string DesignTableText::ShapeFromFileName(const std::string& p)
{
    size_t s = p.find_last_of("/\\"); std::string n = s == std::string::npos ? p : p.substr(s + 1);
    size_t a = n.find("DT_HWO_"); if (a == std::string::npos) return "";
    std::string r = n.substr(a + 7); size_t d = r.find_first_of("._"); return d == std::string::npos ? r : r.substr(0, d);
}

} // namespace hwo
