#include "oil.h"

#include <algorithm>
#include <cmath>

namespace {

struct Ink {
  float r, g, b;
};
Ink ink(uint32_t p) { return {float(p & 255), float(p >> 8 & 255), float(p >> 16 & 255)}; }
float light(uint32_t p) { return float(p & 255) * 0.3f + float(p >> 8 & 255) * 0.59f + float(p >> 16 & 255) * 0.11f; }
float apart(Ink a, Ink b) { return std::abs(a.r - b.r) * 0.35f + std::abs(a.g - b.g) * 0.45f + std::abs(a.b - b.b) * 0.2f; }

// The picture at half the size, and half of that, and so on: what an eye half closed would see.
struct Glance {
  int w, h, shift;
  std::vector<uint32_t> pixels;
  uint32_t at(float x, float y) const {
    return pixels[size_t(std::clamp(int(y) >> shift, 0, h - 1)) * w + size_t(std::clamp(int(x) >> shift, 0, w - 1))];
  }
};
Glance half(const Glance& from) {
  Glance to{(from.w + 1) / 2, (from.h + 1) / 2, from.shift + 1, {}};
  to.pixels.resize(size_t(to.w) * to.h);
  for (int y = 0; y < to.h; ++y)
    for (int x = 0; x < to.w; ++x) {
      uint32_t sum = 0, r = 0, g = 0, b = 0;
      for (int i = 0; i < 4; ++i) {
        const uint32_t p = from.pixels[size_t(std::min(y * 2 + i / 2, from.h - 1)) * from.w + std::min(x * 2 + i % 2, from.w - 1)];
        const uint32_t a = p >> 24;
        sum += a, r += (p & 255) * a, g += (p >> 8 & 255) * a, b += (p >> 16 & 255) * a;
      }
      if (sum) to.pixels[size_t(y) * to.w + x] = (sum / 4) << 24 | (b / sum) << 16 | (g / sum) << 8 | r / sum;
    }
  return to;
}

// Browsers run a function slowly until it has been called often, so the work is cut into calls: a stroke, or a row.
#define PIECE [[gnu::noinline]]

struct Studio {
  std::vector<uint32_t>& image;
  std::vector<uint8_t> ridge;  // how thick the paint is
  int width, height;
  float unit, phase;
  uint32_t random;

  float any(float low, float high) {
    random ^= random << 13, random ^= random >> 17, random ^= random << 5;
    return low + (high - low) * float(random >> 8) / float(1 << 24);
  }
  PIECE void stroke(const Glance& see, const Glance& edges, float radius, float x, float y, Ink c);
  PIECE void touch(const uint32_t* was, int y);
  PIECE void blend(const uint32_t* was, const uint32_t* dry, int y);
  PIECE void shine(const uint32_t* was, int y);
};

void Studio::stroke(const Glance& see, const Glance& edges, float radius, float x, float y, Ink c) {
  const float apart_by = float(1 << edges.shift);
  float bristle[64], load[64];

  // No two strokes come off the palette quite alike: a little lighter or darker, warmer or cooler.
  const float tone = any(0.9f, 1.12f), warm = any(-0.07f, 0.07f);
  c = {c.r * tone * (1 + warm), c.g * tone, c.b * tone * (1 - warm * 1.4f)};
  const int hairs = std::clamp(int(radius * 2 / 0.8f), 2, 64);
  float carry = 0;
  for (int k = 0; k < hairs; ++k) {
    carry = hairs > 10 ? carry * 0.72f + any(-0.8f, 0.8f) : carry * 0.45f + any(-1, 1);
    bristle[k] = carry, load[k] = any(0, 0.22f);
  }
  const float body = any(70, 120);

  // It follows the form: along edges, never over them.
  const float flow = 0.5f * std::sin(x / unit * 0.006f + phase) + 0.6f * std::sin(y / unit * 0.008f + phase * 2 + x / unit * 0.003f);
  float dx = std::cos(flow), dy = std::sin(flow);
  if (any(0, 1) < 0.5f) dx = -dx, dy = -dy;
  const int most = int(any(4, 12));
  float px[13], py[13];
  int points = 1;
  px[0] = x, py[0] = y;
  while (points <= most) {
    const float gx = light(edges.at(x + apart_by, y)) - light(edges.at(x - apart_by, y));
    const float gy = light(edges.at(x, y + apart_by)) - light(edges.at(x, y - apart_by));
    const float steep = std::sqrt(gx * gx + gy * gy);
    if (steep > 4) {
      float ax = -gy / steep, ay = gx / steep;
      if (ax * dx + ay * dy < 0) ax = -ax, ay = -ay;
      const float trust = std::min(1.f, steep / 24) * 0.8f;
      dx += (ax - dx) * trust, dy += (ay - dy) * trust;
      const float long_ = std::sqrt(dx * dx + dy * dy) + 1e-6f;
      dx /= long_, dy /= long_;
    }
    const float nx = x + dx * radius, ny = y + dy * radius;
    if (nx < 0 || ny < 0 || nx >= float(width) || ny >= float(height)) break;
    const uint32_t there = see.at(nx, ny);
    if (there >> 24 < 40 || (points > 1 && apart(ink(there), c) > 13)) break;
    x = nx, y = ny;
    px[points] = x, py[points++] = y;
  }
  if (points < 2) px[1] = px[0] + dx * radius * 0.7f, py[1] = py[0] + dy * radius * 0.7f, points = 2;

  const float length = float(points - 1) * radius, step = 0.75f;
  for (float gone = 0; gone < length; gone += step) {
    const float at = gone / radius;
    const int i = std::min(int(at), points - 2);
    const float t = at - float(i), qx = px[i] + (px[i + 1] - px[i]) * t, qy = py[i] + (py[i + 1] - py[i]) * t;
    // The way across turns smoothly from one piece to the next.
    const int j = std::min(i + 1, points - 2);
    float wx = (px[i + 1] - px[i]) * (1 - t) + (px[j + 1] - px[j]) * t, wy = (py[i + 1] - py[i]) * (1 - t) + (py[j + 1] - py[j]) * t;
    const float far = std::sqrt(wx * wx + wy * wy) + 1e-6f;
    wx /= far, wy /= far;
    for (int k = 0; k < hairs; ++k) {
      const float s = (float(k) + 0.5f) / float(hairs) * 2 - 1, round = radius * (1 - std::sqrt(1 - s * s));
      if (gone < round || gone > length - round * 0.6f - load[k] * length) continue;
      const int ix = int(qx - wy * s * radius), iy = int(qy + wx * s * radius);
      if (ix < 0 || iy < 0 || ix >= width || iy >= height) continue;
      const size_t p = size_t(iy) * width + ix;
      const float shade = 1 + bristle[k] * 0.035f;
      const auto put = [shade](float v) { return uint32_t(std::clamp(v * shade, 0.f, 255.f)); };
      image[p] = (image[p] & 0xff000000u) | put(c.b) << 16 | put(c.g) << 8 | put(c.r);
      ridge[p] = uint8_t(std::clamp(body + bristle[k] * 26 + 34 * std::abs(s) * std::abs(s) - 20 * gone / length, 0.f, 255.f));
    }
  }
}

void Studio::touch(const uint32_t* was, int y) {
  for (size_t p = size_t(y) * width, end = p + width; p < end; ++p) {
    const Ink have = ink(image[p]), want = ink(was[p]);
    const float touch = std::clamp((apart(have, want) - 26) / 30, 0.f, 0.85f);
    if (touch <= 0) continue;
    const auto put = [touch](float a, float b) { return uint32_t(a + (b - a) * touch); };
    image[p] = (image[p] & 0xff000000u) | put(have.b, want.b) << 16 | put(have.g, want.g) << 8 | put(have.r, want.r);
  }
}

void Studio::blend(const uint32_t* was, const uint32_t* dry, int y) {
  for (int x = 1; x + 1 < width; ++x) {
    const size_t p = size_t(y) * width + x, near[] = {p - 1, p + 1, p - width, p + width};
    uint32_t rb = (dry[p] & 0xff00ff) * 4, g = (dry[p] & 0xff00) * 4;
    bool rim = false;
    for (const size_t q : near) rb += dry[q] & 0xff00ff, g += dry[q] & 0xff00, rim |= was[q] >> 24 < 40;
    if (!rim) image[p] = (dry[p] & 0xff000000u) | (rb >> 3 & 0xff00ff) | (g >> 3 & 0xff00);
  }
}

void Studio::shine(const uint32_t* was, int y) {
  const int up = y ? width : 0, below = y + 1 < height ? width : 0;
  for (int x = 0; x < width; ++x) {
    const size_t p = size_t(y) * width + x;
    const uint32_t a = was[p] >> 24;
    if (!a) {
      image[p] = 0;
      continue;
    }
    const int left = x ? 1 : 0, right = x + 1 < width ? 1 : 0;
    const float relief = std::clamp((float(ridge[p + below + right]) - float(ridge[p - up - left])) * 0.0021f, -0.17f, 0.2f);
    const Ink c = ink(image[p]);
    const float glint = relief > 0 ? relief * 26 : 0;
    const auto put = [&](float v) { return uint32_t(std::clamp(v * (1 + relief) + glint, 0.f, 255.f)); };
    image[p] = a << 24 | put(c.b) << 16 | put(c.g) << 8 | put(c.r);
  }
}

}  // namespace

void oil(std::vector<uint32_t>& image, int width, int height, float unit, float broad, float fine, uint32_t seed) {
  std::vector<Glance> glances{{width, height, 0, image}};
  while (glances.size() < 5) glances.push_back(half(glances.back()));
  Studio studio{image, std::vector<uint8_t>(image.size(), 90), width, height, unit, 0, seed * 2246822519u | 1};
  studio.phase = studio.any(0, 6);

  for (float radius = broad; radius >= fine * 0.99f; radius *= 0.5f) {
    int squint = 0;  // the wider the brush, the less it sees
    while (squint < 4 && radius > 1.6f * float(1 << squint)) ++squint;
    const Glance &see = glances[size_t(squint)], &edges = glances[size_t(std::min(squint + 1, 4))];
    const float spacing = std::max(1.5f, radius * (radius == broad ? 1.8f : 1.25f));
    const int across = int(float(width) / spacing) + 1, down = int(float(height) / spacing) + 1, count = across * down;
    int hop = 7919;  // strokes land all over, not in rows
    while (count % hop == 0) ++hop;
    for (int n = 0, cell = 0; n < count; ++n, cell = (cell + hop) % count) {
      const float x = (float(cell % across) + studio.any(0, 1)) * spacing, y = (float(cell / across) + studio.any(0, 1)) * spacing;
      if (x >= float(width) || y >= float(height)) continue;
      const uint32_t seen = see.at(x, y);
      if (seen >> 24 < 40) continue;
      const float wrong = apart(ink(seen), ink(image[size_t(int(y)) * width + int(x)]));
      if (radius != broad && wrong < (radius < fine * 1.9f ? 6 + 0.1f * light(seen) : 9 + 0.13f * light(seen))) continue;
      studio.stroke(see, edges, radius, x, y, ink(seen));
    }
  }

  const uint32_t* was = glances[0].pixels.data();
  for (int y = 0; y < height; ++y) studio.touch(was, y);  // last: an eye, a stamen, a lit window
  {
    const std::vector<uint32_t> dry = image;  // wet paint runs together a little where strokes meet
    for (int y = 1; y + 1 < height; ++y) studio.blend(was, dry.data(), y);
  }
  for (int y = 0; y < height; ++y) studio.shine(was, y);  // light from the upper left, over the ridges
}
