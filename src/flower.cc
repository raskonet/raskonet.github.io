#include "flower.h"

#include <algorithm>

namespace {

struct Color {
  float r, g, b;
};
struct Ink {  // a pixel being built up, with its coverage
  Color c{0, 0, 0};
  float a = 0;
};

float sine(float x) {  // no libm in the page
  constexpr float kPi = 3.14159265f;
  while (x > kPi) x -= 2 * kPi;
  while (x < -kPi) x += 2 * kPi;
  if (x > kPi / 2) x = kPi - x;
  if (x < -kPi / 2) x = -kPi - x;
  const float s = x * x;
  return x * (1 - s / 6 * (1 - s / 20 * (1 - s / 42 * (1 - s / 72))));
}
float cosine(float x) { return sine(x + 1.57079633f); }
float size_of(float x) { return x < 0 ? -x : x; }
float ease(float x) {
  x = std::clamp(x, 0.0f, 1.0f);
  return x * x * (3 - 2 * x);
}
Color mix(Color a, Color b, float k) { return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k}; }

void over(Ink& under, Color c, float a) {
  const float out = a + under.a * (1 - a);
  if (out <= 0) return;
  under.c = mix(under.c, c, a / out);
  under.a = out;
}

// A ring of petals, each lying over the one before it, all the way round.
struct Whorl {
  int count;
  float length, width;      // of a petal; width is relative to length
  Color heart, belly, tip;  // along the petal
  float warm;               // where the heart's colour ends
  Color shade;              // what a petal casts on the one beneath
};

const Whorl kFrangipani[] = {
    {5, 1.0f, 0.86f, {244, 150, 20}, {255, 214, 92}, {255, 251, 240}, 0.52f, {176, 104, 40}},
};
const Whorl kMarigold[] = {
    {13, 1.0f, 0.42f, {150, 40, 4}, {226, 92, 8}, {250, 140, 20}, 0.7f, {110, 26, 2}},
    {11, 0.80f, 0.46f, {164, 48, 4}, {238, 112, 10}, {255, 162, 30}, 0.7f, {128, 34, 2}},
    {8, 0.58f, 0.54f, {184, 62, 4}, {246, 134, 14}, {255, 186, 48}, 0.7f, {146, 44, 2}},
    {5, 0.36f, 0.72f, {200, 78, 6}, {250, 156, 24}, {255, 210, 84}, 0.7f, {160, 56, 4}},
};

float half_width(float t) { return t <= 0 || t >= 1 ? 0 : t * __builtin_sqrtf(1 - t * t * t); }

void lay(Ink& ink, const Whorl& w, float x, float y, float angle, float radius) {
  const float length = w.length * radius, cs = cosine(angle), sn = sine(angle);
  const float a = x * cs + y * sn, b = y * cs - x * sn, t = a / length;
  if (t <= 0 || t > 1.15f) return;
  const float half = half_width(t) * w.width * length;
  // The distance to the outline is across the petal, corrected for how the outline slants.
  const float slope = (half_width(std::min(t + 0.01f, 1.0f)) - half_width(std::min(t - 0.01f, 0.99f))) * 50 * w.width;
  const float gap = t < 1 ? (half - size_of(b)) / __builtin_sqrtf(1 + slope * slope)
                          : -__builtin_sqrtf((a - length) * (a - length) + b * b) - 0.5f;
  const float soft = 0.09f * length;
  if (gap < -soft) return;
  if (gap < 0.5f && ink.a > 0) ink.c = mix(ink.c, w.shade, 0.5f * ink.a * ease(1 + std::min(gap, 0.0f) / soft));
  const float cover = std::clamp(gap + 0.5f, 0.0f, 1.0f);
  if (cover <= 0) return;
  Color c = mix(w.heart, w.belly, ease(t / w.warm));
  c = mix(c, w.tip, ease((t - w.warm * 0.55f) / (1 - w.warm * 0.55f)));
  const float v = half > 0 ? std::clamp(b / half, -1.0f, 1.0f) : 0;
  c = mix(c, w.shade, 0.13f * ease(-v) + 0.10f * ease(1 - size_of(v) * 7) * (1 - t));  // the petal curls, along a crease
  over(ink, c, cover);
}

}  // namespace

Picture paint(Bloom kind, float radius, float open, float lean) {
  constexpr float kTurn = 6.28318531f;
  Picture p;
  p.side = static_cast<int>(radius * 2.6f) + 2;
  p.pixels.resize(p.side * p.side);
  const Whorl* first = kind == Bloom::Marigold ? kMarigold : kFrangipani;
  const Whorl* last = kind == Bloom::Marigold ? std::end(kMarigold) : std::end(kFrangipani);
  const float r = radius * ease(open);
  lean += (1 - open) * 1.2f;  // buds unwind as they open
  for (int py = 0; py < p.side; ++py)
    for (int px = 0; px < p.side; ++px) {
      const float x = px + 0.5f - p.side * 0.5f, y = py + 0.5f - p.side * 0.5f;
      Ink ink;
      const float sx = x - 0.05f * r, sy = y - 0.12f * r, far = __builtin_sqrtf(sx * sx + sy * sy);
      over(ink, {24, 4, 4}, 0.5f * ease((1.08f * r - far) / (0.45f * r + 0.01f)));
      if (x * x + y * y < 1.1f * r * r + 2)
        for (const Whorl* w = first; w != last; ++w) {
          const float gap = kTurn / w->count, start = lean + (w - first) * 0.9f;
          // Start behind the petal this pixel is nearest and finish just ahead of it: every petal then overlaps the
          // last one, with no first and no last.
          int nearest = 0;
          float best = -2 * radius;
          for (int i = 0; i < w->count; ++i) {
            const float along = x * cosine(start + i * gap) + y * sine(start + i * gap);
            if (along > best) best = along, nearest = i;
          }
          for (int i = nearest - 1; i <= nearest + 1; ++i) lay(ink, *w, x, y, start + i * gap, r);
        }
      auto byte = [](float v) { return static_cast<uint32_t>(std::clamp(v, 0.0f, 255.0f) + 0.5f); };
      p.pixels[py * p.side + px] = byte(ink.a * 255) << 24 | byte(ink.c.b) << 16 | byte(ink.c.g) << 8 | byte(ink.c.r);
    }
  return p;
}
