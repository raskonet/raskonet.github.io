// Checks that the ground repeats from its seed, is bare above and solid below, grows its roots downwards, and that
// whoever lives there can be painted and found at any time.
#undef NDEBUG
#include "creatures.h"

#include <cassert>
#include <cmath>
#include <iostream>

int main() {
  for (int w : {1, 300, 900}) {
    const int h = 1500;
    const std::vector<Soil::Box> quiet{{20, 260, 200, 350}, {20, 940, 280, 1060}};
    Soil a(w, h, 1, 60, 5, quiet), b(w, h, 1, 60, 5, quiet);
    int last = 0;
    assert(!a.grow(1e9f));  // nothing to grow in yet
    while (const int row = a.paint()) {
      assert(row >= last && row <= h);
      last = row;
    }
    assert(last == h && !a.paint());
    while (b.paint()) {}
    a.varnish(), b.varnish();
    assert(a.pixels() == b.pixels());
    Soil c(w, h, 1, 60, 5, quiet);  // the one that is handed the painting grows the same roots in it
    std::copy(a.pixels().begin(), a.pixels().end(), c.canvas());
    c.adopt();
    while (c.grow(700)) {}
    while (b.grow(700)) {}
    assert(b.pixels() == c.pixels());
    for (int x = 0; x < w; ++x) assert(a.pixels()[size_t(x)] >> 24 == 0);
    for (size_t i = size_t(w) * 200; i < a.pixels().size(); ++i) assert(a.pixels()[i] >> 24 == 255);

    const auto bare = a.pixels();
    while (a.grow(500)) {}
    for (size_t i = size_t(w) * 520; i < bare.size(); ++i) assert(a.pixels()[i] == bare[i]);
    if (w > 1) assert(a.pixels() != bare);
    while (a.grow(1e9f)) assert(a.top() <= a.bottom());

    Creatures all(a, w, h, 1, 5);
    for (int i = 0; i < all.poses(); ++i) assert(all.paint(i).size() == size_t(all.wide) * all.tall);
    for (float t : {0.f, 1.f, 5.f, 7.3f, 5000.f})
      for (const auto& s : all.at(t, 0, float(h), 900, 1500)) {
        assert(s.pose >= 0 && s.pose < float(all.poses()) && s.alpha >= 0 && s.alpha <= 1);
        for (float v : {s.a, s.b, s.c, s.d, s.e, s.f}) assert(std::isfinite(v));
      }
  }
  // No words, and hardly any ground; then words everywhere, and room for no one.
  Soil small(200, 90, 2, 20, 1, {}), full(300, 900, 1, 40, 1, {{0, 0, 300, 900}});
  while (small.paint()) {}
  while (full.paint()) {}
  assert(full.homes().empty());
  Creatures(small, 200, 90, 2, 1).at(1, 0, 90, 0, 90);
  std::cout << "soil ok\n";
}
