// ============================================================================
// StormRailAlgo.cpp  —  Storm Rail 배치 계산 (CAA 비의존, 단위 테스트 대상)
// ============================================================================
#include "StormRailAlgo.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <sstream>

namespace StormRail {

static std::string Fmt(const char* f, double a, double b = 0, double c = 0) {
  char buf[256]; std::snprintf(buf, sizeof(buf), f, a, b, c); return buf;
}

std::vector<Interval> Merge(std::vector<Interval> iv) {
  std::sort(iv.begin(), iv.end(), [](const Interval& x, const Interval& y){ return x.a < y.a; });
  std::vector<Interval> out;
  for (const Interval& i : iv) {
    if (i.len() <= 0) continue;
    if (!out.empty() && i.a <= out.back().b) out.back().b = std::max(out.back().b, i.b);
    else out.push_back(i);
  }
  return out;
}

std::vector<Interval> Subtract(const Interval& base, const std::vector<Interval>& cuts) {
  std::vector<Interval> parts{base};
  for (const Interval& c : cuts) {
    std::vector<Interval> next;
    for (const Interval& p : parts) {
      if (c.b <= p.a || c.a >= p.b) { next.push_back(p); continue; }
      if (c.a > p.a) next.push_back({p.a, c.a});
      if (c.b < p.b) next.push_back({c.b, p.b});
    }
    parts.swap(next);
  }
  return parts;
}

void DistributeBrackets(const Params& p, Piece& pc) {
  const double inner = std::max(pc.length() - 2.0 * p.endOffset, 1.0);
  const int    spans = std::max(1, (int)std::lround(inner / p.bracketPitch));
  pc.pitch         = inner / spans;
  pc.leftBracket   = 1;
  pc.rightBracket  = 1;
  pc.centerBracket = spans - 1;
  pc.bracketS.clear();
  for (int j = 0; j <= spans; ++j) pc.bracketS.push_back(pc.s0 + p.endOffset + j * pc.pitch);
}

// 간섭 판정: 높이가 Item 높이범위(+이격) 안에 있고 길이 범위가 겹치면 간섭
static bool Hits(const Obstacle& o, double a, double b, const Params& p) {
  return p.height >= o.y0 - p.clearance && p.height <= o.y1 + p.clearance &&
         o.s0 - p.clearance < b && o.s1 + p.clearance > a;
}

static void AddSegment(const Params& p, const Interval& seg, WallSide wall, bool opposite,
                       const std::string& prefix, int& seq, Result& r) {
  if (seg.len() < p.minSegment) {
    r.log.push_back(Fmt("SKIP  %.0f mm 짧은 구간 생략", seg.len()));
    return;
  }
  const int    n  = std::max(1, (int)std::ceil(seg.len() / p.maxPieceLen - 1e-9));
  const double pl = seg.len() / n;
  for (int k = 0; k < n; ++k) {
    Piece pc;
    pc.wall = wall; pc.opposite = opposite; pc.split = n > 1;
    pc.s0 = seg.a + k * pl; pc.s1 = pc.s0 + pl;
    char nm[64]; std::snprintf(nm, sizeof(nm), "%s-%02d", prefix.c_str(), ++seq); pc.name = nm;
    DistributeBrackets(p, pc);
    r.pieces.push_back(pc);
  }
  std::string msg = Fmt(opposite ? "OPP   반대면 %.0f mm" : "RAIL  %.0f mm", seg.len());
  if (n > 1) msg += Fmt(" → %.0f 초과, %.0f분할", p.maxPieceLen, (double)n);
  msg += Fmt(" · 간격 %.0f → %.0f 균등", p.bracketPitch, r.pieces.back().pitch);
  r.log.push_back(msg);
}

Result Compute(const Params& p, double from, double to,
               const std::vector<Obstacle>& obstacles,
               const std::string& prefix, int& seq) {
  Result r;
  const Interval run{std::min(from, to), std::max(from, to)};
  r.log.push_back(Fmt("FR/TO %.0f → %.0f · 높이 %.0f", from, to, p.height));
  if (run.len() < p.minSegment || p.bracketPitch <= 0 || p.maxPieceLen <= 0) {
    r.log.push_back("STOP  길이 또는 입력값이 유효하지 않아 생성하지 않습니다");
    return r;
  }

  // 1) 본선 Cutting
  std::vector<Interval> cutsRaw;
  for (const Obstacle& o : obstacles) {
    if (o.wall != WALL_MAIN || !Hits(o, run.a, run.b, p)) continue;
    if (!o.active) { r.clashes.push_back(o.id); r.log.push_back("CLASH " + o.id + " 간섭 지정 해제 → Rail 관통"); continue; }
    cutsRaw.push_back({std::max(run.a, o.s0 - p.clearance), std::min(run.b, o.s1 + p.clearance)});
    r.log.push_back("CUT   " + o.id + Fmt(" %.0f~%.0f (이격 %.0f 포함)", o.s0 - p.clearance, o.s1 + p.clearance, p.clearance));
  }
  r.cuts = Merge(cutsRaw);
  for (const Interval& seg : Subtract(run, r.cuts)) AddSegment(p, seg, WALL_MAIN, false, prefix, seq, r);

  // 2) 반대 면 보충
  if (p.createOpposite) {
    for (const Interval& c : r.cuts) {
      std::vector<Interval> oc;
      for (const Obstacle& o : obstacles)
        if (o.wall == WALL_OPPOSITE && o.active && Hits(o, c.a, c.b, p)) {
          oc.push_back({o.s0 - p.clearance, o.s1 + p.clearance});
          r.log.push_back("OPP   반대면 " + o.id + " 간섭 → 해당 구간 제외");
        }
      for (const Interval& seg : Subtract(c, Merge(oc))) AddSegment(p, seg, WALL_OPPOSITE, true, prefix, seq, r);
    }
  }
  r.ok = !r.pieces.empty();
  return r;
}

std::vector<ReportRow> Aggregate(const std::string& deck, const std::vector<Result>& results) {
  std::map<std::pair<long,int>, ReportRow> agg;   // (length, center) → row
  for (const Result& r : results)
    for (const Piece& pc : r.pieces) {
      const long L = std::lround(pc.length());
      ReportRow& row = agg[{L, pc.centerBracket}];
      row.deck = deck; row.length = L; row.qty += 1;
      row.left = pc.leftBracket; row.center = pc.centerBracket; row.right = pc.rightBracket;
    }
  std::vector<ReportRow> rows;
  for (auto& kv : agg) rows.push_back(kv.second);
  std::sort(rows.begin(), rows.end(), [](const ReportRow& a, const ReportRow& b){ return a.length > b.length; });
  return rows;
}

std::string ToTsv(const std::vector<ReportRow>& rows) {
  std::ostringstream os;
  os << "DECK\tLENGTH\tQTY\tLEFT BRACKET\tCENTER BRACKET\tRIGHT BRACKET\n";
  for (const ReportRow& r : rows)
    os << r.deck << '\t' << r.length << '\t' << r.qty << '\t' << r.left << '\t' << r.center << '\t' << r.right << '\n';
  return os.str();
}

} // namespace StormRail
