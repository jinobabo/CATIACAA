// HWOOcxReader.h - OCX file -> OcxModel (streaming, one pass). Pure C++14.
#ifndef HWOOcxReader_H
#define HWOOcxReader_H
#include "HWOOcxModel.h"
#include <istream>

namespace hwo { namespace ocx {

// Reads the whole stream. Returns false on an XML error (model.parseError set; the part read so far stays in the model).
// Accepts any root prefix; namespace must contain "3docx" or "ocx" (else parseError). Works for schema 2.8.x and 3.x.
bool ReadOcx(std::istream& is, OcxModel& model);

// Convenience: opens a narrow (UTF-8 / ANSI) path. The CAA command opens wide paths itself and calls ReadOcx(istream).
bool ReadOcxFile(const std::string& path, OcxModel& model);

// Unit helpers ("Um" "Umm" "Ucm" ...). Return false for an unknown unit (value is then used as-is).
bool LengthToMm(const std::string& unit, double& factor);

} }
#endif
