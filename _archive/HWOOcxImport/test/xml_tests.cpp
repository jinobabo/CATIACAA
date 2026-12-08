// xml_tests.cpp - reader robustness: malformed XML must fail with a message (never crash / hang), valid constructs must parse.
#include "HWOOcxXml.h"
#include "HWOOcxReader.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>
using namespace hwo::ocx;
static int fails = 0;
static void T(bool c, const char* what) { std::printf("%s  %s\n", c ? "PASS" : "FAIL", what); if (!c) fails++; }
static std::string Run(const std::string& xml, int* starts = 0, std::string* text = 0)
{
    std::istringstream is(xml); XmlPullReader x(is); int s = 0;
    for (int guard = 0; guard < 100000; guard++) {
        XmlEvent e = x.Next();
        if (e == XmlEvent::Start) s++;
        if (e == XmlEvent::Text && text) *text += x.Text();
        if (e == XmlEvent::Eof) { if (starts) *starts = s; return ""; }
        if (e == XmlEvent::Error) { if (starts) *starts = s; return x.Error(); }
    }
    return "HANG";
}
int main()
{
    int n; std::string t;
    T(Run("<a><b/><c x='1' y=\"2\"></c></a>", &n).empty() && n == 3, "valid: self-closing, single/double quotes");
    T(Run("\xEF\xBB\xBF<?xml version='1.0'?><!-- c ---><!DOCTYPE a [<!ENTITY q 'x'>]><a/>", &n).empty() && n == 1, "BOM, PI, comment ending --->(lenient), DOCTYPE with subset");
    t.clear(); T(Run("<a>x &amp; &lt;y&gt; &#65;&#x42; &#xAC00;<![CDATA[<raw> ]] ]]></a>", 0, &t).empty() && t == "x & <y> AB \xEA\xB0\x80<raw> ]] ", "entities (incl. Korean code point) + CDATA");
    T(!Run("<a><b></a>").empty(), "mismatched end tag -> error");
    T(!Run("<a><b>").empty(), "EOF inside element -> error");
    T(!Run("<a>&bogus;</a>").empty(), "unknown entity -> error");
    T(!Run("<a x=1/>").empty(), "unquoted attribute -> error");
    T(!Run("<a x='1' x='2'/>").empty(), "duplicate attribute -> error");
    T(!Run("<a/><b/>").empty(), "second root -> error");
    T(!Run("").empty(), "empty input -> error");
    T(!Run("<a><!-- unterminated </a>").empty(), "unterminated comment -> error");
    T(!Run("<a><![CDATA[ x </a>").empty(), "unterminated CDATA -> error");
    T(!Run("text<a/>").empty(), "text before root -> error");
    // numbers: locale independent
    bool ok; T(std::fabs(ToDouble("1e-3", &ok) - 0.001) < 1e-15 && ok, "1e-3");
    T(ToDouble("-0.5", &ok) == -0.5 && ok, "-0.5");
    T(ToDouble(".5", &ok) == 0.5 && ok, ".5");
    T(ToDouble("5.", &ok) == 5.0 && ok, "5.");
    T(ToDouble("1E+2", &ok) == 100.0 && ok, "1E+2");
    T(std::fabs(ToDouble("-14.37073", &ok) + 14.37073) < 1e-12 && ok, "-14.37073");
    ToDouble("1,5", &ok); T(!ok, "'1,5' rejected (not a decimal comma)");
    ToDouble("abc", &ok); T(!ok, "'abc' rejected");
    std::vector<double> w; SplitWords("  4.8 -19.4665   20.672 ", w); T(w.size() == 3 && w[1] == -19.4665, "SplitWords");
    // OCX-level rejection
    { OcxModel m; std::istringstream is("<root xmlns='urn:x'/>"); T(!ReadOcx(is, m) && !m.parseError.empty(), "non-OCX root rejected"); }
    { OcxModel m; std::istringstream is("<x:ocxXML xmlns:x='urn:other'/>"); T(!ReadOcx(is, m), "ocxXML with foreign namespace rejected"); }
    { OcxModel m; std::istringstream is("<ocx:ocxXML schemaVersion='2.8.6' xmlns:ocx='http://data.dnvgl.com/Schemas/ocxXSD'/>"); T(ReadOcx(is, m) && m.schemaVersion == "2.8.6", "OCX 2.8.6 (dnvgl ns) accepted"); }
    // random truncations of a valid fixture never crash
    { FILE* f = std::fopen("fixtures/mini_ok.ocx", "rb"); std::string s; char b[4096]; size_t r; while (f && (r = std::fread(b, 1, sizeof b, f)) > 0) s.append(b, r); if (f) std::fclose(f);
      int crashes = 0; for (size_t cut = 0; cut < s.size(); cut += 7) { OcxModel m; std::istringstream is(s.substr(0, cut)); ReadOcx(is, m); if (cut < s.size() - 20 && m.parseError.empty()) crashes++; }
      T(crashes == 0 && !s.empty(), "every truncation of mini_ok.ocx -> clean parse error"); }
    std::printf("%s (%d failed)\n", fails ? "TESTS FAILED" : "ALL TESTS PASSED", fails);
    return fails ? 1 : 0;
}
