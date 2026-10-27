// g++ -std=c++17 -I../PrivateInterfaces test_core.cpp ../StormRailCore.m/src/StormRailAlgo.cpp -o test_core && ./test_core
#include "StormRailAlgo.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace StormRail;

static int fails = 0;
#define CHECK(c) do{ if(!(c)){ std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); ++fails; } }while(0)
static bool near(double a, double b, double t = 0.5) { return std::fabs(a - b) <= t; }

int main() {
  Params p;   // 900 / 1200 / 15 / 50 / 6000

  // 1. 원문 예시: 1200 입력 → 근사값 균등 배분, 양 끝 15
  { Piece pc; pc.s0 = 0; pc.s1 = 4743; DistributeBrackets(p, pc);
    CHECK(pc.centerBracket == 3); CHECK(near(pc.pitch, (4743 - 30) / 4.0));
    CHECK(near(pc.bracketS.front(), 15)); CHECK(near(pc.bracketS.back(), 4728)); }

  // 2. 원문 예시: 8m 1-Piece → 4m × 2, Center Bracket 감소
  { int seq = 0; Result r = Compute(p, 0, 8000, {}, "SR-T", seq);
    CHECK(r.ok); CHECK(r.pieces.size() == 2);
    CHECK(near(r.pieces[0].length(), 4000)); CHECK(r.pieces[0].split);
    CHECK(r.pieces[0].centerBracket == 2); }

  // 3. Door 간섭 Cutting + 반대면 보충 (NAV-DK 예시와 같은 배치)
  { std::vector<Obstacle> ob = {
      {"D-N01", WALL_MAIN, 3900, 4800, 0, 2000, true},     // Door
      {"FB-N01", WALL_MAIN, 10700, 11300, 600, 1400, true}, // Fire Box (높이 900 걸림)
      {"NB-N01", WALL_MAIN, 14200, 15200, 1500, 2100, true} // Notice Board (높이 안 걸림)
    };
    int seq = 0; Result r = Compute(p, 0, 17400, ob, "SR-NAV", seq);
    CHECK(r.cuts.size() == 2);
    CHECK(near(r.cuts[0].a, 3850) && near(r.cuts[0].b, 4850));
    int main_ = 0, opp = 0; for (auto& pc : r.pieces) (pc.opposite ? opp : main_)++;
    CHECK(opp == 2);           // Door 1000 + Fire Box 700
    CHECK(main_ == 4);         // 3850 / 5800 / 6050 → 3025 × 2
    Piece last = r.pieces[main_ - 1]; CHECK(near(last.length(), 3025)); }

  // 4. 반대면에도 Door가 있으면 그 구간은 제외
  { std::vector<Obstacle> ob = { {"D-A", WALL_MAIN, 5000, 5800, 0, 2000, true}, {"D-B", WALL_OPPOSITE, 5200, 6000, 0, 2000, true} };
    int seq = 0; Result r = Compute(p, 0, 12000, ob, "SR", seq);
    for (auto& pc : r.pieces) if (pc.opposite) CHECK(false);  // 4950~5150 = 200 < 300 → 생략
  }

  // 5. 간섭 지정 해제 → Cutting 없이 관통 + Clash 보고
  { std::vector<Obstacle> ob = { {"D-X", WALL_MAIN, 2000, 2800, 0, 2000, false} };
    int seq = 0; Result r = Compute(p, 0, 5000, ob, "SR", seq);
    CHECK(r.cuts.empty()); CHECK(r.clashes.size() == 1); CHECK(r.pieces.size() == 1); }

  // 6. Deck별 집계
  { int seq = 0; Result a = Compute(p, 0, 8000, {}, "SR", seq), b = Compute(p, 0, 8000, {}, "SR", seq);
    auto rows = Aggregate("D-DK", {a, b}); CHECK(rows.size() == 1); CHECK(rows[0].qty == 4); CHECK(rows[0].length == 4000);
    std::printf("%s", ToTsv(rows).c_str()); }

  std::printf(fails ? "\n%d FAILED\n" : "\nALL PASSED\n", fails);
  return fails ? 1 : 0;
}
