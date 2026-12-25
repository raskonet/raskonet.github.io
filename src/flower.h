#pragma once
#include <cstdint>
#include <vector>

enum class Bloom { Frangipani, Marigold };

// A square picture of a flower, with its shadow. Pixels are ABGR, alpha not multiplied in.
struct Picture {
  int side = 0;
  std::vector<uint32_t> pixels;
};

// `radius` is the open flower's, in pixels; `open` runs from 0 to 1; `lean` turns it, in radians.
Picture paint(Bloom kind, float radius, float open, float lean);
