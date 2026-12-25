// Paints a picture again in oils: broad strokes first, finer ones where it matters, and light across the ridges.
#pragma once
#include <cstdint>
#include <vector>

// `image` is ABGR. `broad` is half the width of the widest brush, in pixels, and `fine` of the finest.
// `unit` is how many pixels make one CSS pixel. What was transparent stays so.
void oil(std::vector<uint32_t>& image, int width, int height, float unit, float broad, float fine, uint32_t seed);
