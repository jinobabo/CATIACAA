// HWOOcxXml.h - minimal streaming (pull) XML reader for OCX files. Pure C++14, no CAA, no third-party library.
//   - reads from std::istream in 64 KB chunks: memory does not grow with the file size (OCX of a whole ship = several 100 MB)
//   - handles: UTF-8 BOM, <?xml?>/<?pi?>, comments, CDATA, DOCTYPE (skipped), entities (&lt; &gt; &amp; &quot; &apos; &#n; &#xh;)
//   - well-formedness: end-tag / start-tag match, unterminated constructs, EOF inside an element -> Error with line number
//   - names: QName() keeps the prefix ("ocx:Panel"), Local() strips it ("Panel"); attributes are looked up by local name
#ifndef HWOOcxXml_H
#define HWOOcxXml_H
#include <istream>
#include <string>
#include <vector>

namespace hwo { namespace ocx {

struct XmlAttr { std::string qname, local, value; };

enum class XmlEvent { Start, End, Text, Eof, Error };

class XmlPullReader
{
public:
    explicit XmlPullReader(std::istream& is);
    XmlEvent Next();                                       // Start / End / Text (non-blank only) / Eof / Error
    const std::string& QName() const { return _qname; }    // Start / End
    const std::string& Local() const { return _local; }    // Start / End
    const std::vector<XmlAttr>& Attrs() const { return _attrs; }
    const std::string* Attr(const char* local) const;       // by local name (prefix ignored), NULL if missing
    const std::string& Text() const { return _text; }      // Text (entities decoded, not trimmed)
    int Depth() const { return (int)_stack.size(); }       // after Start: depth of this element (root = 1)
    long Line() const { return _evLine; }                  // line where the current event started
    const std::string& Error() const { return _err; }
    long long BytesRead() const { return _bytes; }
private:
    int  Get();                                             // next byte or -1
    int  Peek();
    bool Expect(const char* s);                             // consume exact string
    bool SkipUntil(const char* term);                       // consume up to and including term
    bool ReadName(std::string& out);
    void SkipWs();
    bool Decode(std::string& s);                            // entities in place
    XmlEvent Fail(const std::string& msg);
    void SetName(const std::string& q);

    std::istream& _is;
    std::vector<char> _buf; size_t _pos, _len;
    long _line, _evLine; long long _bytes;
    std::string _qname, _local, _text, _err;
    std::vector<XmlAttr> _attrs;
    std::vector<std::string> _stack;
    bool _pendingEnd, _started, _rootClosed, _failed;
};

void SplitWords(const std::string& s, std::vector<double>& out);   // "1 2.5 -3" -> numbers (locale-independent)
double ToDouble(const std::string& s, bool* ok = 0);              // locale-independent strtod

} }
#endif
