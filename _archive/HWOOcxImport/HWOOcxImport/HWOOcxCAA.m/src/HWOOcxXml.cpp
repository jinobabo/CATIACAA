// HWOOcxXml.cpp - see HWOOcxXml.h
#include "HWOOcxXml.h"
#include <cmath>
#include <cstring>

namespace hwo { namespace ocx {

static const size_t kChunk = 65536;

XmlPullReader::XmlPullReader(std::istream& is)
    : _is(is), _buf(kChunk), _pos(0), _len(0), _line(1), _evLine(1), _bytes(0),
      _pendingEnd(false), _started(false), _rootClosed(false), _failed(false) {}

int XmlPullReader::Get()
{
    if (_pos >= _len) {
        if (!_is) return -1;
        _is.read(&_buf[0], (std::streamsize)_buf.size());
        _len = (size_t)_is.gcount(); _pos = 0;
        if (_len == 0) return -1;
    }
    int c = (unsigned char)_buf[_pos++]; _bytes++;
    if (c == '\n') _line++;
    return c;
}
int XmlPullReader::Peek()
{
    if (_pos >= _len) {
        if (!_is) return -1;
        _is.read(&_buf[0], (std::streamsize)_buf.size());
        _len = (size_t)_is.gcount(); _pos = 0;
        if (_len == 0) return -1;
    }
    return (unsigned char)_buf[_pos];
}
bool XmlPullReader::Expect(const char* s) { for (; *s; ++s) if (Get() != (unsigned char)*s) return false; return true; }
bool XmlPullReader::SkipUntil(const char* term)
{
    size_t n = std::strlen(term); std::string win;           // rolling window: correct for "--->" / "?? >" style overlaps
    for (;;) {
        int c = Get(); if (c < 0) return false;
        win.push_back((char)c); if (win.size() > n) win.erase(0, 1);
        if (win.size() == n && win == term) return true;
    }
}
static bool IsNameStart(int c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_' || c == ':' || c >= 0x80; }
static bool IsNameChar(int c) { return IsNameStart(c) || (c >= '0' && c <= '9') || c == '-' || c == '.'; }
static bool IsWs(int c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
void XmlPullReader::SkipWs() { while (IsWs(Peek())) Get(); }
bool XmlPullReader::ReadName(std::string& out)
{
    out.clear(); int c = Peek(); if (!IsNameStart(c)) return false;
    while (IsNameChar(Peek())) out.push_back((char)Get());
    return true;
}
void XmlPullReader::SetName(const std::string& q)
{
    _qname = q; size_t p = q.find(':'); _local = p == std::string::npos ? q : q.substr(p + 1);
}
const std::string* XmlPullReader::Attr(const char* local) const
{
    for (size_t i = 0; i < _attrs.size(); i++) if (_attrs[i].local == local) return &_attrs[i].value;
    return 0;
}
static void PutUtf8(std::string& o, unsigned long cp)
{
    if (cp < 0x80) o.push_back((char)cp);
    else if (cp < 0x800) { o.push_back((char)(0xC0 | (cp >> 6))); o.push_back((char)(0x80 | (cp & 0x3F))); }
    else if (cp < 0x10000) { o.push_back((char)(0xE0 | (cp >> 12))); o.push_back((char)(0x80 | ((cp >> 6) & 0x3F))); o.push_back((char)(0x80 | (cp & 0x3F))); }
    else { o.push_back((char)(0xF0 | (cp >> 18))); o.push_back((char)(0x80 | ((cp >> 12) & 0x3F))); o.push_back((char)(0x80 | ((cp >> 6) & 0x3F))); o.push_back((char)(0x80 | (cp & 0x3F))); }
}
bool XmlPullReader::Decode(std::string& s)
{
    if (s.find('&') == std::string::npos) return true;
    std::string o; o.reserve(s.size());
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] != '&') { o.push_back(s[i]); continue; }
        size_t e = s.find(';', i); if (e == std::string::npos || e - i > 12) return false;
        std::string n = s.substr(i + 1, e - i - 1);
        if (n == "lt") o.push_back('<'); else if (n == "gt") o.push_back('>'); else if (n == "amp") o.push_back('&');
        else if (n == "quot") o.push_back('"'); else if (n == "apos") o.push_back('\'');
        else if (n.size() > 1 && n[0] == '#') {
            unsigned long cp = 0; bool hex = n[1] == 'x' || n[1] == 'X'; size_t k = hex ? 2 : 1; if (k >= n.size()) return false;
            for (; k < n.size(); k++) { int c = n[k], d;
                if (c >= '0' && c <= '9') d = c - '0'; else if (hex && c >= 'a' && c <= 'f') d = c - 'a' + 10; else if (hex && c >= 'A' && c <= 'F') d = c - 'A' + 10; else return false;
                cp = cp * (hex ? 16 : 10) + d; if (cp > 0x10FFFF) return false; }
            PutUtf8(o, cp);
        } else return false;
        i = e;
    }
    s.swap(o); return true;
}
XmlEvent XmlPullReader::Fail(const std::string& msg) { _failed = true; _err = "XML line " + std::to_string(_line) + ": " + msg; return XmlEvent::Error; }

XmlEvent XmlPullReader::Next()
{
    if (_failed) return XmlEvent::Error;
    if (_pendingEnd) { _pendingEnd = false; _stack.pop_back(); if (_stack.empty()) _rootClosed = true; return XmlEvent::End; }
    if (!_started) { _started = true; if (Peek() == 0xEF) { Get(); if (Get() != 0xBB || Get() != 0xBF) return Fail("invalid byte order mark"); } }
    for (;;) {
        _evLine = _line;
        int c = Peek();
        if (c < 0) {
            if (!_stack.empty()) return Fail("end of file inside <" + _stack.back() + ">");
            if (!_rootClosed) return Fail("no root element");
            return XmlEvent::Eof;
        }
        if (c != '<') {                                        // character data
            _text.clear();
            while ((c = Peek()) >= 0 && c != '<') _text.push_back((char)Get());
            bool blank = true; for (size_t i = 0; i < _text.size(); i++) if (!IsWs((unsigned char)_text[i])) { blank = false; break; }
            if (blank) continue;
            if (_stack.empty()) return Fail("text outside the root element");
            if (!Decode(_text)) return Fail("bad entity in text");
            return XmlEvent::Text;
        }
        Get();                                                 // '<'
        c = Peek();
        if (c == '?') { if (!SkipUntil("?>")) return Fail("unterminated <?...?>"); continue; }
        if (c == '!') {
            Get();
            if (Peek() == '-') { if (!Expect("--")) return Fail("bad comment"); if (!SkipUntil("-->")) return Fail("unterminated comment"); continue; }
            if (Peek() == '[') {
                if (!Expect("[CDATA[")) return Fail("bad <![ section");
                _text.clear();
                for (;;) { int d = Get(); if (d < 0) return Fail("unterminated CDATA");
                    _text.push_back((char)d);
                    size_t L = _text.size(); if (L >= 3 && _text[L - 1] == '>' && _text[L - 2] == ']' && _text[L - 3] == ']') { _text.resize(L - 3); break; } }
                if (_stack.empty()) return Fail("CDATA outside the root element");
                return XmlEvent::Text;
            }
            int depth = 0;                                     // DOCTYPE (with optional internal subset)
            for (;;) { int d = Get(); if (d < 0) return Fail("unterminated <!DOCTYPE"); if (d == '[') depth++; else if (d == ']') depth--; else if (d == '>' && depth <= 0) break; }
            continue;
        }
        if (c == '/') {                                        // end tag
            Get(); std::string n; if (!ReadName(n)) return Fail("bad end tag name");
            SkipWs(); if (Get() != '>') return Fail("'>' expected after </" + n);
            if (_stack.empty() || _stack.back() != n) return Fail("end tag </" + n + "> does not match <" + (_stack.empty() ? std::string("(none)") : _stack.back()) + ">");
            SetName(n); _stack.pop_back(); if (_stack.empty()) _rootClosed = true;
            return XmlEvent::End;
        }
        std::string n; if (!ReadName(n)) return Fail("bad element name");
        if (_rootClosed) return Fail("second root element <" + n + ">");
        SetName(n); _attrs.clear();
        for (;;) {
            bool ws = IsWs(Peek()); SkipWs();
            int d = Peek();
            if (d == '>') { Get(); _stack.push_back(n); return XmlEvent::Start; }
            if (d == '/') { Get(); if (Get() != '>') return Fail("'>' expected after '/' in <" + n); _stack.push_back(n); _pendingEnd = true; return XmlEvent::Start; }
            if (!ws) return Fail("whitespace expected between attributes in <" + n);
            XmlAttr a; if (!ReadName(a.qname)) return Fail("bad attribute name in <" + n);
            SkipWs(); if (Get() != '=') return Fail("'=' expected after attribute " + a.qname);
            SkipWs(); int q = Get(); if (q != '"' && q != '\'') return Fail("quote expected for attribute " + a.qname);
            for (;;) { int e = Get(); if (e < 0) return Fail("unterminated attribute value"); if (e == q) break; if (e == '<') return Fail("'<' in attribute value"); a.value.push_back((char)e); }
            if (!Decode(a.value)) return Fail("bad entity in attribute " + a.qname);
            size_t p = a.qname.find(':'); a.local = p == std::string::npos ? a.qname : a.qname.substr(p + 1);
            for (size_t i = 0; i < _attrs.size(); i++) if (_attrs[i].qname == a.qname) return Fail("duplicate attribute " + a.qname);
            _attrs.push_back(a);
        }
    }
}

// ------------------------------------------------------------------ numbers (independent of the C locale set by the host)
static const double kPow10[] = { 1e0,1e1,1e2,1e3,1e4,1e5,1e6,1e7,1e8,1e9,1e10,1e11,1e12,1e13,1e14,1e15,1e16,1e17,1e18,1e19,1e20,1e21,1e22 };
static bool ParseNum(const char*& p, const char* end, double& v)
{
    while (p < end && IsWs((unsigned char)*p)) p++;
    if (p >= end) return false;
    bool neg = false; if (*p == '+' || *p == '-') { neg = *p == '-'; p++; }
    unsigned long long m = 0; int digits = 0, exp10 = 0; bool any = false;
    while (p < end && *p >= '0' && *p <= '9') { any = true; if (digits < 19) { m = m * 10 + (*p - '0'); if (m) digits++; } else exp10++; p++; }
    if (p < end && *p == '.') { p++; while (p < end && *p >= '0' && *p <= '9') { any = true; if (digits < 19) { m = m * 10 + (*p - '0'); if (m) digits++; exp10--; } p++; } }
    if (!any) return false;
    if (p < end && (*p == 'e' || *p == 'E')) {
        const char* s = p; p++; bool en = false; if (p < end && (*p == '+' || *p == '-')) { en = *p == '-'; p++; }
        int e = 0; bool ed = false; while (p < end && *p >= '0' && *p <= '9') { ed = true; if (e < 10000) e = e * 10 + (*p - '0'); p++; }
        if (!ed) p = s; else exp10 += en ? -e : e;
    }
    double d = (double)m;
    if (exp10 > 0) d = exp10 <= 22 ? d * kPow10[exp10] : d * std::pow(10.0, exp10);
    else if (exp10 < 0) d = -exp10 <= 22 ? d / kPow10[-exp10] : d * std::pow(10.0, exp10);
    v = neg ? -d : d; return true;
}
double ToDouble(const std::string& s, bool* ok)
{
    const char* p = s.c_str(); const char* e = p + s.size(); double v = 0; bool r = ParseNum(p, e, v);
    while (p < e && IsWs((unsigned char)*p)) p++;
    if (ok) *ok = r && p == e;
    return r ? v : 0.0;
}
void SplitWords(const std::string& s, std::vector<double>& out)
{
    out.clear(); const char* p = s.c_str(); const char* e = p + s.size(); double v;
    for (;;) { const char* q = p; if (!ParseNum(p, e, v)) break; out.push_back(v); if (p == q) break; }
}

} }
