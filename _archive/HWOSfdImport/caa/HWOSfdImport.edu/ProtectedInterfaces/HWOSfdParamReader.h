// HWOSfdParamReader.h - reads the parameter CSV produced by step_to_sfd_params.py
#ifndef HWOSfdParamReader_H
#define HWOSfdParamReader_H
#include "HWOSfdTypes.h"
namespace hwo {
class SfdParamReader {
public:
    // Returns false if the file cannot be opened or the header is invalid.
    bool Read(const std::string& path, std::vector<MemberRecord>& out, std::vector<std::string>& errors);
};
}
#endif
