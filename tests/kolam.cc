// Checks that the line is whole, closed and unbroken, however it bends.
#undef NDEBUG
#include "kolam.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <random>

int main() {
  std::mt19937 random(1);
  for (int n : {1, 4, 10})
    for (int round = 0; round < 300; ++round) {
      Kolam k(n);
      for (const Point& p : diamond(n))
        for (int d : {0, 1}) {
          const int x = int(p.x), y = int(p.y);
          if (std::abs(x + kX[d]) + std::abs(y + kY[d]) > n) continue;
          const float bend = round && random() % 3 == 0;
          k.set(x, y, d, bend);
          assert(k.bend(x, y, d) == bend && k.bend(x + kX[d], y + kY[d], d + 2) == bend);
        }
      size_t steps = 0;
      for (const auto& loop : k.trace()) {
        steps += loop.size() - 1;
        assert(loop.front().x == loop.back().x && loop.front().y == loop.back().y);
        for (size_t i = 1; i < loop.size(); ++i) {
          assert(std::hypot(loop[i].x - loop[i - 1].x, loop[i].y - loop[i - 1].y) < 0.2);
          assert(std::fabs(loop[i].x) + std::fabs(loop[i].y) < n + 0.6);
        }
      }
      assert(steps == diamond(n).size() * 4 * Kolam::kSteps);  // each quarter turn drawn once
    }
  std::cout << "kolam ok\n";
}
