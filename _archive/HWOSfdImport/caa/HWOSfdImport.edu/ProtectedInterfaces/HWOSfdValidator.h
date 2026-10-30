// HWOSfdValidator.h - geometric & data checks before any CATIA object is created
#ifndef HWOSfdValidator_H
#define HWOSfdValidator_H
#include "HWOSfdTypes.h"
namespace hwo {
class SfdValidator {
public:
    explicit SfdValidator(const ImportOptions& o) : opt_(o) {}
    // Returns empty string when valid, else reason.
    std::string Check(const MemberRecord& m) const;
private:
    ImportOptions opt_;
};
}
#endif
