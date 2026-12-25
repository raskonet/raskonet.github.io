#include "kolam.h"

#include <cstdlib>
#include <utility>

namespace {
constexpr float kTurn = 0.38f;    // how far from its dot the line turns back
constexpr float kHandle = 0.21f;  // rounds four turns into a circle
}  // namespace

std::vector<Point> diamond(int n) {
  std::vector<Point> dots;
  for (int y = -n; y <= n; ++y)
    for (int x = std::abs(y) - n; x <= n - std::abs(y); ++x) dots.push_back({float(x), float(y)});
  return dots;
}

float Kolam::bend(int x, int y, int d) const {
  const int nx = x + kX[d], ny = y + kY[d];
  if (std::abs(nx) + std::abs(ny) > n) return 1;
  if (d >= 2) x = nx, y = ny;
  return bends[((y + n) * (2 * n + 1) + x + n) * 2 + (d & 1)];
}

void Kolam::set(int x, int y, int d, float bend) { bends[((y + n) * (2 * n + 1) + x + n) * 2 + d] = bend; }

void Kolam::quarter(int x, int y, int from, int to, std::vector<Point>& out) const {
  // Crossing lines run diagonally through the midpoint; turning ones run along the edge.
  auto end = [&](int at, int other, Point& p, Point& handle) {
    const float b = bend(x, y, at), r = 0.5f + (kTurn - 0.5f) * b, back = 0.7071f * (1 - b), side = 0.7071f + 0.2929f * b;
    p = {x + r * kX[at], y + r * kY[at]};
    handle = {p.x + kHandle * (side * kX[other] - back * kX[at]), p.y + kHandle * (side * kY[other] - back * kY[at])};
  };
  Point a, b, c, d;
  end(from, to, a, b);
  end(to, from, d, c);
  for (int i = 0; i < kSteps; ++i) {
    const float t = float(i) / kSteps, s = 1 - t;
    const float wa = s * s * s, wb = 3 * s * s * t, wc = 3 * s * t * t, wd = t * t * t;
    out.push_back({wa * a.x + wb * b.x + wc * c.x + wd * d.x, wa * a.y + wb * b.y + wc * c.y + wd * d.y});
  }
}

std::vector<std::vector<Point>> Kolam::trace() const {
  const int side = 2 * n + 1;
  std::vector<bool> seen(side * side * 4);  // one quarter turn per dot and corner
  std::vector<std::vector<Point>> loops;
  for (const Point& dot : diamond(n))
    for (int corner = 0; corner < 4; ++corner) {
      int x = int(dot.x), y = int(dot.y), from = corner, spin = 1;
      std::vector<Point> loop;
      for (;;) {
        const int to = (from + spin) & 3;
        const int at = ((y + n) * side + x + n) * 4 + (spin > 0 ? from : to);
        if (seen[at]) break;
        seen[at] = true;
        quarter(x, y, from, to, loop);
        from = to;
        if (bend(x, y, to) < 0.5f) {  // into the neighbour, round the other side of its dot
          x += kX[to], y += kY[to];
          from = (to + 2) & 3;
          spin = -spin;
        }
      }
      if (loop.empty()) continue;
      loop.push_back(loop.front());
      loops.push_back(std::move(loop));
    }
  return loops;
}
