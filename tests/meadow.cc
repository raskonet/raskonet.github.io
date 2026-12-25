// Checks that the garden repeats from its seed and leaves no seam where the page above ends.
#undef NDEBUG
#include "meadow.h"

#include <cassert>
#include <iostream>

int main() {
  for (int w : {1, 300, 900}) {
    const int h = 400;
    Meadow a(w, h, 1, 5), b(w, h, 1, 5);
    const auto bare = a.pixels();
    while (a.paint()) {}
    while (b.paint()) {}
    assert(a.pixels() == b.pixels());
    assert(!a.paint());
    if (w > 1) assert(a.pixels() != bare);
    a.varnish(), b.varnish();
    assert(a.pixels() == b.pixels());
    for (int x = 0; x < w; ++x) assert(a.pixels()[size_t(x)] == 0xff14164au);  // --earth
  }
  std::cout << "meadow ok\n";
}
