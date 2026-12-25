// The brush every painting shares: src/meadow.cc above the ground, src/soil.cc under it, src/creatures.cc in it.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

class Easel {
 public:
  const std::vector<uint32_t>& pixels() const { return pixels_; }  // ABGR

  struct Colour {
    float r, g, b;
  };

 protected:
  struct Vec {
    float x, y, z;
  };
  static constexpr float kPi = 3.14159265f;
  // The page above the garden ends in this. It is --earth in site.css.
  static constexpr Colour kEarth{74, 22, 20};

  // `unit` is how many pixels make one CSS pixel. The same seed paints the same picture.
  Easel(int width, int height, float unit, uint32_t seed)
      : width_(width), height_(height), unit_(unit), random_(seed * 2654435761u | 1), pixels_(size_t(width) * height) {}
  ~Easel() = default;

  static float smooth(float a, float b, float x) {
    x = std::clamp((x - a) / (b - a), 0.f, 1.f);
    return x * x * (3 - 2 * x);
  }
  static Colour mix(Colour a, Colour b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
  }
  static Colour lit(Colour c, float by) { return {c.r * by, c.g * by, c.b * by}; }

  static float speck(int x, int y) {
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u;
    h = (h ^ h >> 13) * 1274126177u;
    return float((h ^ h >> 16) >> 8) / float(1 << 24);
  }
  static float noise(float x, float y) {
    const float fx = std::floor(x), fy = std::floor(y);
    const int ix = int(fx), iy = int(fy);
    x -= fx, y -= fy;
    x *= x * (3 - 2 * x), y *= y * (3 - 2 * y);
    const float a = speck(ix, iy), b = speck(ix + 1, iy), c = speck(ix, iy + 1), d = speck(ix + 1, iy + 1);
    return a + (b - a) * x + (c - a) * y + (a - b - c + d) * x * y;
  }

  float any(float low, float high) {
    random_ ^= random_ << 13;
    random_ ^= random_ >> 17;
    random_ ^= random_ << 5;
    return low + (high - low) * float(random_ >> 8) / float(1 << 24);
  }

  // What is left of a colour once the place it is in has had its say.
  virtual Colour seen(Colour c, float, float) const { return c; }

  void dab(float x, float y, float radius, Colour c, float alpha) {
    c = seen(c, x, y);
    const float reach = radius + 0.5f;
    const int x0 = std::max(0, int(std::ceil(x - reach))), x1 = std::min(width_ - 1, int(std::floor(x + reach)));
    const int y0 = std::max(1, int(std::ceil(y - reach))), y1 = std::min(height_ - 2, int(std::floor(y + reach)));
    const int r = int(std::clamp(c.r, 0.f, 255.f)), g = int(std::clamp(c.g, 0.f, 255.f)), b = int(std::clamp(c.b, 0.f, 255.f));
    for (int py = y0; py <= y1; ++py)
      for (int px = x0; px <= x1; ++px) {
        const float dx = float(px) - x, dy = float(py) - y;
        const float far = dx * dx + dy * dy;
        if (far >= reach * reach) continue;
        const float cover = std::min(1.f, reach - std::sqrt(far));
        const int a = int(cover * alpha * 256);
        uint32_t& p = pixels_[size_t(py) * width_ + px];
        if (p >> 24 < 255) {  // on bare canvas the paint brings its own opacity
          const float was = float(p >> 24) / 255, now = was + (1 - was) * float(a) / 256, share = now > 0 ? float(a) / 256 / now : 0;
          const auto ink = [share](uint32_t old, int c) { return uint32_t(float(old) + (float(c) - float(old)) * share + 0.5f); };
          p = uint32_t(now * 255 + 0.5f) << 24 | ink(p >> 16 & 255, b) << 16 | ink(p >> 8 & 255, g) << 8 | ink(p & 255, r);
          continue;
        }
        const int pr = p & 255, pg = p >> 8 & 255, pb = p >> 16 & 255;
        p = 0xff000000u | uint32_t(pb + ((b - pb) * a >> 8)) << 16 | uint32_t(pg + ((g - pg) * a >> 8)) << 8 |
            uint32_t(pr + ((r - pr) * a >> 8));
      }
  }

  // Pulls a loaded brush along a surface: at(t, s) is a point t of the way along and s, from -1 to 1, across.
  template <class Surface>
  void brush(const Surface& at, float length, float width, Colour base, Colour tip, float rough) {
    const float hair = std::clamp(width * 0.09f, 0.55f, 1.5f * unit_);
    const int hairs = std::max(1, int(width / hair));
    const int steps = std::max(3, int(length / (hair * 0.9f)));
    float load = 0;
    for (int k = 0; k < hairs; ++k) {
      const float s = hairs > 1 ? -1 + 2 * (float(k) + 0.5f) / float(hairs) : 0;
      load = load * 0.55f + any(-rough, rough);  // neighbouring hairs carry nearly the same paint
      const float end = 1 - any(0, 0.05f);
      for (int i = 0; i <= steps; ++i) {
        const float t = float(i) / float(steps) * end;
        const Vec p = at(t, s);
        dab(p.x, p.y, hair, lit(mix(base, tip, t), p.z * (1 + load)), 0.8f);
      }
    }
  }

  int width_, height_;
  float unit_;
  uint32_t random_;
  std::vector<uint32_t> pixels_;
};
