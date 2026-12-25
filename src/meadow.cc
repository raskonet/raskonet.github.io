#include "meadow.h"

#include "oil.h"

// Dusk: a low sun behind the flowers, and dark between their feet.
Meadow::Colour Meadow::ground(float x, float y) const {
  const float v = y / float(height_), cx = x / unit_, cy = y / unit_, off = (x / float(width_) - 0.66f) / 0.3f, sun = 1 / (1 + off * off);
  const float cloud = noise(cx / 210 + 3 * noise(cx / 400, cy / 90), cy / 30) * 0.7f + noise(cx / 70, cy / 13 + 40) * 0.3f;
  Colour c = mix(kEarth, {118, 42, 34}, smooth(0.04f, 0.32f, v));
  c = mix(c, {186, 88, 52}, smooth(0.16f, 0.56f, v) * (0.35f + 0.65f * sun));
  c = mix(c, {246, 176, 98}, smooth(0.3f, 0.6f, v) * sun * sun * 0.85f);
  c = mix(c, {92, 36, 48}, 0.75f * smooth(0.5f, 0.72f, cloud) * smooth(0.05f, 0.2f, v));
  return mix(c, {30, 26, 24}, smooth(0.52f, 0.8f, v));
}

Meadow::Meadow(int width, int height, float unit, uint32_t seed)
    : Easel(width, height, unit, seed) {
  for (int y = 0; y < height; ++y)
    for (int x = 0; x < width; ++x) {
      const Colour c = ground(float(x), float(y));
      // Noise hides the bands of a slow gradient; the first and last rows stay exact.
      const float n = y && y < height - 1 ? any(0, 1) : 0.5f;
      pixels_[size_t(y) * width + x] = 0xff000000u | uint32_t(c.b + n) << 16 | uint32_t(c.g + n) << 8 | uint32_t(c.r + n);
    }

  dusk_ = pixels_;

  constexpr int kLayers = 5;
  const float w = float(width), h = float(height), phase = any(0, 6);
  for (int layer = 0; layer < kLayers; ++layer) {
    const float depth = float(layer) / (kLayers - 1);
    // Far plants stand higher. Drifts keep the top from being a hedge, and it dips in the middle.
    const auto top = [&](float x) {
      const float side = std::abs(x / w * 2 - 1);
      return h * (0.36f + 0.29f * depth - 0.13f * side * side + 0.05f * std::sin(x / unit * 0.011f + phase + layer * 2.1f) +
                  0.03f * std::sin(x / unit * 0.027f + phase * 2 + layer));
    };
    const auto sow = [&](float spacing, auto kind, float low, float high) {
      for (float x = any(-spacing, 0) * unit; x < w + spacing * unit; x += spacing * unit * any(0.6f, 1.4f))
        plants_.push_back({kind(x), x, top(x) + h * any(low, high), depth});
    };
    const float size = 0.45f + 0.8f * depth;
    sow(5 * size, [&](float) { return any(0, 1) < 0.6f ? Blade : Leaf; }, -0.03f, 0.22f);
    const size_t first = plants_.size();
    // Kinds come in drifts, the way they seed themselves.
    sow(34 * size, [&](float x) {
      const float drift = std::sin(x / unit * 0.008f + layer * 1.7f + phase) * 2 + any(-1.6f, 1.6f);
      return drift < -1.6f ? Poppy : drift < -0.5f ? Marigold : drift < 0.7f ? Cosmos : drift < 1.9f ? Daisy : Lace;
    }, -0.05f, 0.16f);
    if (layer < 4) sow(120 * size, [](float) { return Spire; }, -0.15f, -0.04f);
    std::sort(plants_.begin() + long(first), plants_.end(), [](const Plant& a, const Plant& b) { return a.y < b.y; });
  }
}

Meadow::Colour Meadow::seen(Colour c, float x, float y) const {
  // Distance is dusk between here and there, and everything sinks into the shade at its feet.
  const float deep = smooth(0.8f, 0.99f, y / float(height_));
  const int px = std::clamp(int(x), 0, width_ - 1), py = std::clamp(int(y), 0, height_ - 1);
  const uint32_t p = dusk_[size_t(py) * width_ + px];
  return mix(c, {float(p & 255), float(p >> 8 & 255), float(p >> 16 & 255)}, std::max(0.5f * (1 - depth_), deep));
}

void Meadow::stem(Vec from, Vec bend, Vec to, float width, Colour base, Colour tip) {
  const float length = std::hypot(to.x - from.x, to.y - from.y);
  brush([&](float t, float s) {
    const float a = (1 - t) * (1 - t), b = 2 * t * (1 - t), c = t * t;
    return Vec{a * from.x + b * bend.x + c * to.x + s * width / 2 * (1 - 0.5f * t), a * from.y + b * bend.y + c * to.y, 1 - 0.25f * s};
  }, length, width, base, tip, 0.12f);
}

void Meadow::leaf(Vec from, float angle, float length, float width) {
  const float bend = any(-0.7f, 0.7f), warm = any(0, 1);
  const Colour base = mix({28, 44, 34}, {44, 50, 30}, warm), tip = mix({84, 112, 78}, {134, 130, 72}, warm);
  brush([=](float t, float s) {
    const float a = angle + bend * t, w = width / 2 * std::pow(std::sin(kPi * std::pow(t, 0.75f)), 0.9f);
    const float vein = std::abs(s) < 0.12f ? 1.25f : s < 0 ? 1.08f : 0.82f;
    return Vec{from.x + std::cos(a) * length * t - std::sin(a) * s * w, from.y + std::sin(a) * length * t + std::cos(a) * s * w, vein};
  }, length, width, base, tip, 0.16f);
}

// Most flowers look a little up and a little aside, never flat at you.
Meadow::Bloom Meadow::bloom(float x, float y, float radius) {
  const float pitch = any(0.35f, 1.05f), yaw = any(-0.7f, 0.7f);
  const Vec out{std::sin(yaw) * std::cos(pitch), -std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
  const float flat = std::hypot(out.x, out.z);
  const Vec across{out.z / flat, 0, -out.x / flat};
  const Vec up{out.y * across.z - out.z * across.y, out.z * across.x - out.x * across.z, out.x * across.y - out.y * across.x};
  return {{x, y, 0}, across, up, out, radius};
}

void Meadow::petals(const Bloom& b, std::vector<Petal> all) {
  const auto away = [&](const Petal& p) { return std::cos(p.angle) * b.across.z + std::sin(p.angle) * b.up.z; };
  std::sort(all.begin(), all.end(), [&](const Petal& p, const Petal& q) { return away(p) < away(q); });
  for (const Petal& p : all) {
    const float c = std::cos(p.angle), d = std::sin(p.angle), wave = any(0, 6), turn = any(-0.12f, 0.12f);
    const Vec along{c * b.across.x + d * b.up.x, c * b.across.y + d * b.up.y, c * b.across.z + d * b.up.z};
    const Vec side{-d * b.across.x + c * b.up.x, -d * b.across.y + c * b.up.y, 0};
    brush([&, turn](float t, float s) {
      const float w = p.width / 2 * std::pow(std::max(0.f, std::sin(kPi * (0.06f + 0.94f * std::pow(t, p.belly)))), 0.6f);
      const float r = p.length * t * (1 + 0.05f * std::sin(s * 5 + wave) * t - 0.1f * s * s * t);
      const float rise = p.length * (p.lift * t - p.curl * t * t) + 0.25f * s * s * w;
      const float slope = p.lift - 2 * p.curl * t;
      // Light from the upper left, onto the petal's own slope.
      const float nx = b.out.x - along.x * slope, ny = b.out.y - along.y * slope, nz = b.out.z - along.z * slope;
      const float shine = (-0.45f * nx - 0.65f * ny + 0.6f * nz) / std::sqrt(nx * nx + ny * ny + nz * nz);
      const float edge = 1 - 0.13f * smooth(0.75f, 1, std::abs(s)) - 0.1f * smooth(0.12f, 0, std::abs(s));
      const float x = s + turn * t;
      return Vec{b.at.x + along.x * r + side.x * x * w + b.out.x * rise, b.at.y + along.y * r + side.y * x * w + b.out.y * rise,
                 (0.68f + 0.38f * shine) * edge};
    }, p.length, p.width, p.base, p.tip, 0.09f);
  }
}

void Meadow::heart(const Bloom& b, float radius, Colour dark, Colour light) {
  const int grains = int(30 + radius * 5);
  for (int i = 0; i < grains; ++i) {
    const float r = std::sqrt(float(i) / float(grains)), a = float(i) * 2.39996f;  // the golden angle
    const float q = 1 - r, x = std::cos(a) * r * radius, y = std::sin(a) * r * radius, z = radius * 0.5f * (1 - r * r);
    dab(b.at.x + x * b.across.x + y * b.up.x + z * b.out.x, b.at.y + x * b.across.y + y * b.up.y + z * b.out.y,
        std::max(0.6f, radius * 0.13f), mix(dark, light, std::clamp(q * 0.6f + any(0, 0.6f) - y / radius * 0.1f, 0.f, 1.f)), 0.9f);
  }
}

void Meadow::flower(const Plant& p) {
  const float size = unit_ * (0.45f + 0.95f * depth_);
  const float foot = std::max(p.y + size * any(150, 200) + (p.kind == Spire ? 60 * unit_ : 0), depth_ < 0.5f ? 0 : 0.92f * float(height_)), lean = any(-26, 26) * size;
  const Vec from{p.x + lean, foot, 0}, bend{p.x + lean * any(0.2f, 1.1f), (p.y + foot) / 2, 0};
  const Colour stalk{40, 56, 38}, fresh{98, 116, 70};
  stem(from, bend, {p.x, p.y, 0}, std::max(1.f, 3.2f * size), stalk, fresh);
  if (p.kind != Lace)
    for (int i = 0; i < 2; ++i) {
      const float t = any(0.25f, 0.7f), side = any(0, 1) < 0.5f ? -1.f : 1.f;
      leaf({p.x + lean * (1 - t), foot + (p.y - foot) * t, 0}, -kPi / 2 + side * any(0.4f, 1.1f), any(26, 46) * size, any(8, 14) * size);
    }

  std::vector<Petal> all;
  const float spin = any(0, 6), pick = any(0, 1);
  switch (p.kind) {
    case Cosmos: {
      const Bloom b = bloom(p.x, p.y, any(23, 32) * size);
      const Colour tip = pick < 0.4f ? Colour{238, 158, 150} : pick < 0.7f ? Colour{250, 226, 204} : Colour{208, 84, 98};
      for (int i = 0; i < 8; ++i)
        all.push_back({spin + i * kPi / 4 + any(-0.09f, 0.09f), b.radius * any(0.9f, 1.05f), b.radius * 0.78f, 0.3f, any(0.1f, 0.4f), 1.5f,
                       lit(tip, 0.68f), lit(tip, any(0.95f, 1.1f))});
      petals(b, all);
      heart(b, b.radius * 0.2f, {150, 78, 20}, {255, 206, 92});
      break;
    }
    case Poppy: {
      const Bloom b = bloom(p.x, p.y, any(24, 32) * size);
      const Colour tip = pick < 0.6f ? Colour{226, 66, 40} : Colour{240, 118, 62};
      for (int ring = 0; ring < 2; ++ring) {
        all.clear();
        for (int i = 0; i < 3; ++i)
          all.push_back({spin + ring * kPi / 3 + i * kPi * 2 / 3 + any(-0.1f, 0.1f), b.radius * (1 - 0.1f * ring), b.radius * 1.55f, 0.75f + 0.2f * ring,
                         0.3f, 1.35f, lit(tip, 0.45f), lit(tip, any(0.98f, 1.12f))});
        petals(b, all);
      }
      heart(b, b.radius * 0.2f, {30, 14, 20}, {120, 96, 62});
      break;
    }
    case Marigold: {
      const Bloom b = bloom(p.x, p.y, any(17, 25) * size);
      const Colour tip = pick < 0.6f ? Colour{240, 138, 30} : Colour{248, 172, 52};
      for (int ring = 0; ring < 5; ++ring) {
        const float out = 1 - 0.19f * float(ring);
        const int count = 15 - ring * 2;
        all.clear();
        for (int i = 0; i < count; ++i)
          all.push_back({spin + ring * 0.4f + float(i) * 2 * kPi / float(count) + any(-0.1f, 0.1f), b.radius * out * any(0.92f, 1.06f), b.radius * 0.42f,
                         0.25f + 0.3f * float(ring), 0.25f, 1.9f, lit(tip, 0.42f), lit(tip, any(0.88f, 1.08f))});
        petals(b, all);
      }
      break;
    }
    case Daisy: {
      const Bloom b = bloom(p.x, p.y, any(19, 28) * size);
      const Colour tip = pick < 0.75f ? Colour{252, 238, 214} : Colour{244, 204, 178};
      for (int i = 0; i < 17; ++i)
        all.push_back({spin + float(i) * 2 * kPi / 17 + any(-0.08f, 0.08f), b.radius * any(0.88f, 1.06f), b.radius * 0.3f, 0.15f, any(0.1f, 0.35f), 1.1f,
                       lit(tip, 0.72f), lit(tip, any(0.94f, 1.06f))});
      petals(b, all);
      heart(b, b.radius * 0.29f, {158, 82, 18}, {255, 200, 70});
      break;
    }
    case Spire: {
      const Colour tip = pick < 0.5f ? Colour{190, 104, 122} : Colour{226, 146, 128};
      const float tall = any(62, 92) * size;
      stem({p.x, p.y, 0}, {p.x, p.y - tall / 2, 0}, {p.x - lean * 0.2f, p.y - tall, 0}, 2 * size, fresh, fresh);
      for (int i = 0; i < 30; ++i) {
        const float t = 1 - float(i) / 30, wide = (1 - t * 0.85f) * 9 * size;
        const Bloom b = bloom(p.x - lean * 0.2f * t * t + any(-1, 1) * wide, p.y - tall * t, (6.5f - 4 * t) * size);
        all.clear();
        for (int k = 0; k < 5; ++k)
          all.push_back({spin + i + float(k) * 2 * kPi / 5, b.radius, b.radius * 0.95f, 0.4f, 0.2f, 1.3f, lit(tip, 0.6f), lit(tip, any(0.85f, 1.15f))});
        petals(b, all);
        if (t < 0.8f) dab(b.at.x, b.at.y, std::max(0.6f, 0.9f * size), {252, 226, 180}, 0.9f);
      }
      break;
    }
    case Lace: {
      const float wide = any(20, 30) * size;
      for (int i = 0; i < 17; ++i) {
        const float a = float(i) * 2.39996f, r = std::sqrt((float(i) + 0.5f) / 17) * wide;
        const float x = p.x + std::cos(a) * r, y = p.y - 13 * size + std::sin(a) * r * 0.42f + r * r / wide * 0.25f;
        stem({p.x, p.y, 0}, {(p.x + x) / 2, (p.y + y) / 2 + 3 * size, 0}, {x, y, 0}, std::max(0.8f, size), stalk, fresh);
        for (int k = 0; k < 16; ++k) {
          const float q = any(0, 2 * kPi), far = std::sqrt(any(0, 1)) * 5.2f * size;
          dab(x + std::cos(q) * far, y + std::sin(q) * far * 0.65f, any(0.6f, 1.25f) * size, lit({250, 236, 212}, any(0.72f, 1.02f)), 0.9f);
        }
      }
      break;
    }
    default: break;
  }
}

bool Meadow::paint() {
  if (next_ == plants_.size()) return false;
  const Plant p = plants_[next_++];
  depth_ = p.depth;
  const float size = unit_ * (0.45f + 0.95f * depth_);
  if (p.kind == Blade) {
    const float lean = any(-30, 30) * size, foot = std::max(p.y + any(90, 150) * size, depth_ < 0.5f ? 0 : 0.92f * float(height_)), warm = any(0, 1);
    stem({p.x + lean, foot, 0}, {p.x + lean * 0.9f, (p.y + foot) / 2, 0}, {p.x, p.y, 0}, any(2, 4) * size, {30, 44, 34},
         mix({92, 116, 80}, {158, 142, 82}, warm));
  } else if (p.kind == Leaf) {
    leaf({p.x, p.y + 40 * size, 0}, -kPi / 2 + any(-0.8f, 0.8f), any(36, 70) * size, any(9, 18) * size);
  } else {
    flower(p);
  }
  return next_ < plants_.size();
}

void Meadow::varnish() {
  oil(pixels_, width_, height_, unit_, 8 * unit_, unit_, random_);
  // The page above is one flat colour, so the paint thins out towards it.
  for (int y = 0; y < std::min(height_, int(80 * unit_)); ++y)
    for (int x = 0; x < width_; ++x) {
      uint32_t& p = pixels_[size_t(y) * width_ + x];
      const Colour c = mix(kEarth, {float(p & 255), float(p >> 8 & 255), float(p >> 16 & 255)}, smooth(0, 80, float(y) / unit_));
      p = 0xff000000u | uint32_t(c.b + 0.5f) << 16 | uint32_t(c.g + 0.5f) << 8 | uint32_t(c.r + 0.5f);
    }
}
