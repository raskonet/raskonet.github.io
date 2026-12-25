#include "creatures.h"

#include "oil.h"

namespace {

constexpr float kPi = 3.14159265f;
constexpr int kStep = 8, kSwim = 14, kPulse = 14, kWriggle = 12, kSweep = 24;  // poses in one round of each movement
// How large they are painted, in CSS pixels; most are seen smaller.
constexpr float kMole = 50, kRabbit = 46, kWorm = 34, kKoi = 58, kJelly = 76, kTail = 420;

// Paints one creature in one pose, on bare canvas, facing right.
class Portrait final : Easel {
 public:
  Portrait(int width, int height, float unit, uint32_t seed, float size)
      : Easel(width, height, unit, seed), x_(float(width) / 2), y_(float(height) / 2), z_(size * unit) {}
  std::vector<uint32_t> take() { return std::move(pixels_); }
  void mole(float turn);
  void rabbit();
  void ant(float turn);
  void worm(float turn);
  void koi(int kind, float turn);
  void fry();
  void bubble();
  void jelly(int kind, float turn);
  void tail(float turn);

 private:
  static constexpr Colour kSea{16, 62, 74};  // shows through fins and veils
  void oval(float x, float y, float along, float across, float angle, Colour c, float dent = 0);
  void fur(float x, float y, float along, float across, float angle, float lie, Colour c);
  void limb(float x0, float y0, float x1, float y1, float width, Colour c) {
    const float dx = x1 - x0, dy = y1 - y0, length = std::hypot(dx, dy);
    brush([=](float t, float s) { return Vec{x0 + dx * t - dy / length * s * width / 2, y0 + dy * t + dx / length * s * width / 2, 1 - 0.3f * s}; }, length, width, c, c, 0.05f);
  }
  float x_, y_, z_;
};

// Something round, lit from the upper left.
void Portrait::oval(float x, float y, float along, float across, float angle, Colour colour, float dent) {
  const float c = std::cos(angle), d = std::sin(angle), wave = any(0, 6);
  brush([=](float t, float s) {
    const float u = std::min(1.f, 2 * t / 0.95f - 1), half = std::sqrt(std::max(0.f, 1 - u * u));
    const float lump = 1 + dent * std::sin(3 * u + 2 * s * half + wave), px = u * along * lump, py = s * half * across * lump;
    const float nx = u * c - s * half * d, ny = u * d + s * half * c, nz = std::sqrt(std::max(0.f, 1 - nx * nx - ny * ny));
    return Vec{x + px * c - py * d, y + px * d + py * c, std::max(0.2f, 0.42f - 0.4f * nx - 0.55f * ny + 0.5f * nz)};
  }, along * 2, across * 2, colour, colour, 0.09f);
}

// The same, but made of hairs that lie the way `lie` points.
void Portrait::fur(float x, float y, float along, float across, float angle, float lie, Colour colour) {
  oval(x, y, along, across, angle, lit(colour, 0.8f));
  const float c = std::cos(angle), d = std::sin(angle), hair = std::max(0.55f, 0.6f * unit_), length = 0.2f * std::sqrt(along * across);
  for (int i = int(along * across / (hair * hair) * 0.5f); i > 0; --i) {
    const float a = any(0, 2 * kPi), r = std::sqrt(any(0, 1)), u = std::cos(a) * r, v = std::sin(a) * r;
    const float nx = u * c - v * d, ny = u * d + v * c, q = lie + any(-0.35f, 0.35f);
    const Colour ink = lit(colour, std::max(0.25f, 0.42f - 0.4f * nx - 0.55f * ny + 0.5f * std::sqrt(1 - r * r)) * any(0.72f, 1.3f));
    for (int k = 0; k < 4; ++k)
      dab(x + u * along * c - v * across * d + std::cos(q) * length * float(k) / 4, y + u * along * d + v * across * c + std::sin(q) * length * float(k) / 4, hair, ink, 0.55f);
  }
}

// Nose first, with hands made for digging.
void Portrait::mole(float turn) {
  const float z = z_, back = kPi, step = turn * 2 * kPi;
  const Colour coat{126, 104, 108};
  const Colour skin{226, 146, 132};
  const auto stem = [&](float x0, float y0, float x1, float y1, float wide, Colour c) {
    limb(x_ + x0 * z, y_ + y0 * z, x_ + x1 * z, y_ + y1 * z, std::max(0.6f, wide * z), c);
  };
  stem(-0.72f, 0.18f, -0.98f, 0.06f + 0.05f * std::sin(step), 0.05f, skin);
  for (const float foot : {0.f, kPi}) oval(x_ + (-0.46f + 0.1f * std::cos(step + foot)) * z, y_ + (0.39f - 0.05f * std::max(0.f, std::sin(step + foot))) * z, z * 0.14f, z * 0.055f, 0, lit(skin, foot > 0 ? 1 : 0.7f));
  fur(x_ - 0.16f * z, y_, z * 0.64f, z * 0.42f, 0, back + 0.35f, coat);
  fur(x_ + 0.42f * z, y_ + 0.08f * z, z * 0.36f, z * 0.29f, 0.25f, back - 0.1f, lit(coat, 1.08f));
  // A long pink nose, bristles, and an eye that is not much use.
  for (int i = 0; i < 9; ++i) oval(x_ + (0.68f + 0.03f * float(i)) * z, y_ + (0.15f + 0.008f * float(i)) * z, z * 0.09f, z * (0.13f - 0.0095f * float(i)), 0, mix(coat, skin, float(i) / 6 > 1 ? 1 : float(i) / 6));
  oval(x_ + 0.965f * z, y_ + 0.215f * z, z * 0.05f, z * 0.045f, 0, {244, 150, 144});
  for (int i = 0; i < 5; ++i) stem(0.78f, 0.2f, 0.84f + any(-0.05f, 0.1f), 0.2f + (float(i) - 2) * 0.085f, 0.008f, {196, 170, 158});
  dab(x_ + 0.58f * z, y_ + 0.03f * z, z * 0.034f, {10, 6, 8}, 1);
  dab(x_ + 0.57f * z, y_ + 0.02f * z, z * 0.011f, {250, 236, 220}, 1);
  for (const float hand : {0.12f, 0.4f}) {
    const float stride = step + (hand < 0.3f ? kPi : 0), hx = 0.3f + 0.13f * std::cos(stride), hy = 0.37f - 0.08f * std::max(0.f, std::sin(stride));
    oval(x_ + hx * z, y_ + hy * z, z * 0.15f, z * 0.11f, 0.4f, lit(skin, hand < 0.3f ? 0.8f : 1));
    for (int i = 0; i < 5; ++i) {
      const float a = -0.35f + 0.33f * float(i);
      stem(hx + 0.1f * std::cos(a), hy + 0.07f * std::sin(a), hx + 0.27f * std::cos(a), hy + 0.05f + 0.13f * std::sin(a), 0.035f, {250, 224, 200});
    }
  }
}

// Asleep, with its ears down.
void Portrait::rabbit() {
  const float z = z_, f = 1, back = kPi;
  const Colour coat{178, 132, 98};
  fur(x_ - 0.8f * z, y_ + 0.16f * z, z * 0.16f, z * 0.15f, 0, back, {240, 220, 200});
  fur(x_ - 0.14f * z, y_, z * 0.68f, z * 0.43f, 0.06f, back + 0.4f, coat);
  fur(x_ - 0.42f * z, y_ + 0.12f * z, z * 0.34f, z * 0.29f, 0, back + 0.6f, lit(coat, 1.08f));
  fur(x_ - 0.3f * z, y_ + 0.38f * z, z * 0.27f, z * 0.07f, 0, back, lit(coat, 1.2f));
  fur(x_ + 0.53f * z, y_ + 0.14f * z, z * 0.29f, z * 0.24f, 0.2f, back, lit(coat, 1.12f));
  fur(x_ + 0.5f * z, y_ + 0.37f * z, z * 0.2f, z * 0.065f, 0, back, lit(coat, 1.25f));
  for (const float ear : {0.f, 1.f}) {
    const float ex = x_ + (0.14f + 0.05f * ear) * z, ey = y_ + (-0.2f + 0.12f * ear) * z, a = f * (0.3f - 0.16f * ear);
    fur(ex, ey, z * 0.33f, z * 0.085f, a, back, lit(coat, 0.86f + 0.24f * ear));
    if (ear > 0) oval(ex, ey + 0.012f * z, z * 0.24f, z * 0.038f, a, {214, 142, 124});
  }
  for (int i = 0; i <= 12; ++i) {
    const float t = float(i) / 6 - 1;
    dab(x_ + (0.6f + 0.055f * t) * z, y_ + (0.1f + 0.028f * (1 - t * t)) * z, std::max(0.6f, z * 0.013f), {34, 18, 16}, 0.9f);
  }
  oval(x_ + 0.805f * z, y_ + 0.18f * z, z * 0.034f, z * 0.026f, 0, {226, 130, 124});
}

// Seen from above, the way they are in a pond.
void Portrait::koi(int kind, float turn) {
  const float c = 1, d = 0, wave = turn * 2 * kPi, coat = any(0, 900);
  const Colour pale{250, 234, 212}, patch = kind % 3 == 0 ? Colour{236, 88, 38} : kind % 3 == 1 ? Colour{246, 160, 40} : Colour{52, 40, 52};
  const bool plain = kind == 3;
  // From the nose at 0 to where the tail begins at 1.
  const auto spine = [&](float t, float across) {
    const float x = (1 - 1.55f * t) * z_, y = std::sin(t * 4.2f - wave) * z_ * (0.03f + 0.2f * t * t) + across;
    return Vec{x_ + x * c - y * d, y_ + x * d + y * c, 0};
  };
  const Colour veil = mix(kSea, plain ? patch : pale, 0.62f);
  const auto fin = [&](float t, float side, float angle, float length, float width) {
    const Vec from = spine(t, side * z_ * 0.13f);
    const float a = 0 + kPi + side * angle;
    brush([&, a](float q, float s) {
      const float w = width / 2 * std::pow(q, 0.7f), r = length * q * (1 - 0.18f * s * s);
      return Vec{from.x + std::cos(a) * r - std::sin(a) * s * w, from.y + std::sin(a) * r + std::cos(a) * s * w, 0.9f + 0.16f * std::sin(s * 14)};
    }, length, width, lit(veil, 1.15f), veil, 0.1f);
  };
  for (const float side : {-1.f, 1.f}) {
    fin(0.3f, side, -0.95f, z_ * 0.42f, z_ * 0.32f);
    fin(0.66f, side, -0.7f, z_ * 0.2f, z_ * 0.14f);
    fin(0.98f, side * 0.2f, -1.3f, z_ * 0.6f, z_ * 0.26f);
  }
  const float hair = std::max(0.55f, z_ * 0.022f), wide = z_ * 0.2f;
  for (float t = 0; t <= 1; t += hair * 0.5f / z_)
    for (float s = -1; s <= 1; s += hair * 0.8f / wide) {
      const float w = wide * std::pow(std::sin(kPi * std::pow(0.035f + 0.9f * t, 0.62f)), 0.75f) * std::sqrt(std::min(1.f, 0.25f + t * 14));
      const Vec at = spine(t, s * w);
      const bool marked = plain || noise(t * 5 + coat, s * 1.1f + 5) > 0.54f;
      const float scale = 1 + (t > 0.24f ? 0.07f * std::sin(t * 90 + s * s * 5) * std::cos(s * 13) : 0);
      const float light = (1.04f - 0.42f * s * s + 0.16f * (s * (d - c) > 0 ? std::abs(s) : 0) + (std::abs(s) < 0.09f && t > 0.25f ? 0.08f : 0)) * scale * any(0.95f, 1.05f);
      dab(at.x, at.y, hair, lit(marked ? patch : pale, light), 0.85f);
    }
  for (const float side : {-1.f, 1.f}) {
    const Vec eye = spine(0.085f, side * z_ * 0.095f);
    dab(eye.x, eye.y, z_ * 0.024f, {16, 12, 18}, 1);
  }
}

void Portrait::jelly(int kind, float turn) {
  const Colour coat = kind ? Colour{250, 190, 130} : Colour{238, 150, 150};
  const float z = z_ * 0.62f, c = 1, d = 0, beat = turn * 2 * kPi, squeeze = std::cos(beat);
  const auto put = [&](float x, float y) { return Vec{x_ + (x * c - y * d) * z, y_ + (x * d + y * c) * z - z * 0.6f, 0}; };
  for (int i = 0; i < 15; ++i) {
    const bool arm = i % 3 == 0;  // frilled ones in the middle, threads around them
    const float x = (float(i) / 7 - 1) * (arm ? 0.45f : 0.86f), wave = any(0, 6), length = any(1.5f, 2.6f) * (arm ? 0.8f : 1);
    const float width = arm ? any(4, 6.5f) * unit_ : any(0.7f, 1.3f) * unit_;
    const Colour tip = mix(kSea, coat, 0.12f);
    brush([&](float t, float s) {
      const float sway = std::sin(t * 6 + wave - beat) * 0.13f * t + (arm ? std::sin(t * 34 + wave - beat) * 0.025f : 0);
      Vec at = put(x * (1 - 0.2f * t) * (1 + 0.1f * squeeze) + sway, length * t * (1 - 0.06f * squeeze) + 0.05f);
      at.x += s * width / 2 * (1 - 0.6f * t);
      at.z = 1;
      return at;
    }, length * z, width, mix(kSea, coat, arm ? 0.75f : 0.6f), tip, 0.12f);
  }
  brush([&](float t, float s) {
    const float q = t / 0.95f, wide = std::sqrt(std::max(0.f, 1 - (1 - q) * (1 - q)));  // the crown at 0, the hem at 1
    const float frill = q > 0.9f ? 0.05f * std::sin(s * 26) : 0;
    Vec at = put(s * wide * (1 + 0.12f * squeeze * q), -0.85f - 0.07f * squeeze + (0.95f + 0.07f * squeeze) * q + 0.12f * (1 - s * s) * q + frill);
    const float rib = 0.09f * std::sin(s * 21) * q;
    at.z = 0.52f + 0.5f * q * std::pow(std::abs(s), 3.f) + 0.34f * std::pow(1 - q, 2.f) + 0.24f * smooth(0.82f, 1, q) + rib;
    return at;
  }, z, z * 2, mix(kSea, coat, 0.92f), mix(kSea, coat, 0.7f), 0.05f);
}

void Portrait::ant(float turn) {
  const Colour coat{156, 74, 50};
  for (int i = -1; i <= 1; ++i)
    for (const float side : {-1.f, 1.f})
      for (int k = 1; k < 5; ++k) {
        const float swing = 0.7f * std::sin(turn * 2 * kPi + float(i) * 2 + side);
        dab(x_ + z_ * (float(i) * (0.6f + 0.25f * float(k)) + swing * float(k) / 4), y_ + side * z_ * 0.45f * float(k), 0.4f * unit_, lit(coat, 0.7f), 0.6f);
      }
  dab(x_ - z_ * 1.7f, y_, z_, lit(coat, 0.85f), 1);
  dab(x_, y_, z_ * 0.6f, coat, 1);
  dab(x_ + z_ * 1.3f, y_, z_ * 0.72f, lit(coat, 1.15f), 1);
}

void Portrait::worm(float turn) {
  const float wide = 5 * unit_;
  brush([&](float t, float s) {
    const float squeeze = std::sin(t * 9 - turn * 2 * kPi), off = std::sin(t * 6.5f - turn * 2 * kPi) * z_ * (0.1f + 0.1f * t);
    const float w = wide * (1 - 0.13f * squeeze) / 2 * std::pow(std::max(0.f, std::sin(kPi * (0.04f + 0.92f * t))), 0.4f);
    const float ring = 1 + 0.1f * std::sin(t * z_ / unit_ * 2.6f), saddle = std::abs(t - 0.68f) < 0.055f ? 1.2f : 1;
    return Vec{x_ + (t * 2 - 1) * z_ * (0.94f + 0.05f * squeeze), y_ + off + s * w, (0.86f - 0.38f * s) * ring * saddle};
  }, z_ * 2.4f, wide, {150, 84, 78}, {172, 100, 90}, 0.05f);
}

void Portrait::fry() {
  for (float t = 0; t <= 1; t += 0.04f) dab(x_ + z_ * (0.5f - t), y_, std::max(0.5f, z_ * (t > 0.86f ? 0.16f : 0.19f * std::sin(kPi * (0.15f + 0.8f * t)))), {150, 206, 196}, 0.6f);
}

void Portrait::bubble() {
  for (float a = 0; a < 2 * kPi; a += 0.4f / z_) {
    const float x = std::cos(a), y = std::sin(a);
    dab(x_ + x * z_, y_ + y * z_, 0.5f * unit_, {186, 232, 220}, 0.2f + 0.2f * std::max(0.f, y) + 0.25f * std::max(0.f, -x - y - 0.6f));
  }
  dab(x_ - z_ * 0.35f, y_ - z_ * 0.4f, z_ * 0.16f, {250, 255, 250}, 0.85f);
}

// The end of something. What can be seen of it is mostly where the water is not.
void Portrait::tail(float turn) {
  const float z = z_, beat = turn * 2 * kPi;
  const Colour back{7, 24, 36}, side{20, 62, 74}, glow{150, 240, 214};
  const auto spine = [&](float t) {
    const float bend = 0.13f * std::sin(beat - t * 2.4f) * t * t;
    return Vec{x_ + (-0.98f + 1.42f * t - 0.12f * t * t) * z + bend * 0.5f * z, y_ + (0.86f - 1.72f * t + 0.75f * t * t) * z + bend * z, 1};
  };
  const auto way = [&](float t) {
    const Vec a = spine(t - 0.02f), b = spine(t + 0.02f);
    const float far = std::hypot(b.x - a.x, b.y - a.y);
    return Vec{(b.x - a.x) / far, (b.y - a.y) / far, 0};
  };
  const auto girth = [](float t) { return 0.29f * std::pow(1 - t, 1.25f) + 0.035f; };
  // Flukes, and behind them more flukes, each pair wider than the last, trailing off into rags.
  for (int pair = 0; pair < 4; ++pair) {
    const float t0 = 0.62f + 0.12f * float(pair), reach = 0.2f + 0.115f * float(pair);
    const Vec root = spine(t0), along = way(t0);
    for (const float hand : {-1.f, 1.f}) {
      const float lag = 0.16f * std::sin(beat - 2 - float(pair) * 0.5f) * hand;
      brush([&](float t, float s) {
        const float open = 1.15f + lag + 0.5f * t, c = std::cos(open * hand), d = std::sin(open * hand);
        const float ax = along.x * c - along.y * d, ay = along.x * d + along.y * c;
        const float rag = s > 0 ? 1 + 0.3f * std::sin(t * 23 + float(pair)) * t : 1;
        const float w = 0.44f * reach * std::pow(std::max(0.f, std::sin(kPi * (0.1f + 0.86f * t))), 0.7f) * s * rag - 0.14f * reach * t * t;
        const float rib = 0.24f * std::sin(s * 17 + t * 3);
        return Vec{root.x + (ax * reach * 1.5f * t - along.x * w) * z, root.y + (ay * reach * 1.5f * t - along.y * w) * z, 0.82f + rib + 0.3f * t};
      }, reach * 1.5f * z, reach * 0.8f * z, back, side, 0.12f);
    }
  }
  brush([&](float t, float s) {
    const Vec at = spine(t), along = way(t);
    const float w = girth(t) * z, scale = 0.12f * std::sin(t * 120 + s * s * 6) * std::cos(s * 11);
    return Vec{at.x - along.y * s * w, at.y + along.x * s * w, 0.5f + 0.75f * std::pow(std::max(0.f, s), 2.f) + 0.45f * std::pow(std::max(0.f, -s), 6.f) + scale};
  }, z * 1.75f, z * 0.6f, back, side, 0.1f);
  // Spines along its back, and lights along its side that go on and off in an order.
  for (int i = 0; i < 17; ++i) {
    const float t = 0.05f + 0.052f * float(i), w = girth(t);
    const Vec at = spine(t), along = way(t);
    const float bx = at.x + along.y * w * z, by = at.y - along.x * w * z, high = (0.05f + 0.09f * (1 - t)) * z;
    limb(bx - along.x * 0.02f * z, by - along.y * 0.02f * z, bx + (along.y * 0.8f - along.x * 0.75f) * high, by + (-along.x * 0.8f - along.y * 0.75f) * high, 0.014f * z, back);
    for (int row = 0; row < 3; ++row) {
      const float s = 0.1f + 0.24f * float(row), pulse = std::pow(0.5f + 0.5f * std::sin(beat * 2 - float(i) * 0.55f - float(row)), 3.f);
      const float r = (0.011f - 0.002f * float(row)) * z * (1.15f - t);
      dab(at.x - along.y * s * w * z, at.y + along.x * s * w * z, r * 3, glow, 0.05f + 0.13f * pulse);
      dab(at.x - along.y * s * w * z, at.y + along.x * s * w * z, r, glow, 0.25f + 0.75f * pulse);
    }
  }
}

float smooth(float a, float b, float x) {
  x = std::clamp((x - a) / (b - a), 0.f, 1.f);
  return x * x * (3 - 2 * x);
}
float part(float x) { return x - std::floor(x); }

}  // namespace

Creatures::Creatures(const Soil& soil, int width, int height, float unit, uint32_t seed)
    : soil_(soil), unit_(unit), width_(float(width)), height_(float(height)) {
  const auto add = [&](Kind kind, int coats, int turns) {
    for (int coat = 0; coat < coats; ++coat)
      for (int i = 0; i < turns; ++i) poses_.push_back({kind, coat, float(i) / float(turns)});
  };
  add(Mole, 1, kStep), add(Rabbit, 1, 1), add(Ant, 1, 4), add(Worm, 1, kWriggle);
  add(Koi, 4, kSwim), add(Fry, 1, 1), add(Bubble, 1, 1), add(Jelly, 2, kPulse), add(Tail, 1, kSweep);

  uint32_t random = seed * 747796405u | 1;
  const auto any = [&random](float low, float high) {
    random ^= random << 13, random ^= random >> 17, random ^= random << 5;
    return low + (high - low) * float(random >> 8) / float(1 << 24);
  };
  const float u = unit, w = width_, patch = w * height_ * 0.36f / (u * u) / 100000;
  for (const Soil::Home& home : soil.homes()) {
    if (home.kind == Soil::Home::Ants) {
      for (int i = 0; i < 26; ++i) beasts_.push_back({Ant, look(Ant, 0), 0, 0, home.size, any(0, 1), any(9, 17) * u, 0, 0, &home, 0, home.path.size() - 1});
      continue;
    }
    // It turns back before it would walk behind words, or into the narrow end.
    size_t from = home.middle, to = home.middle;
    const auto open = [&](size_t i) { return soil.away(home.path[i].x, home.path[i].y) > home.size * 0.85f; };
    while (from > 9 && open(from - 1)) --from;
    while (to + 10 < home.path.size() && open(to + 1)) ++to;
    if (home.kind == Soil::Home::Mole) beasts_.push_back({Mole, look(Mole, 0), 0, 0, home.size, any(0, 1), any(20, 30) * u, 0, 0, &home, from, to});
    else beasts_.push_back({Rabbit, look(Rabbit, 0), home.path[home.middle].x, home.path[home.middle].y, home.size, any(0, 1), any(0, 1) < 0.5f ? -1.f : 1.f, 0, 0});
  }
  for (int i = int(patch * 1.6f + 2); i > 0; --i) {
    const float x = any(0, w), y = any(0.08f, 0.5f) * height_, r = any(18, 32) * u;
    if (soil.away(x, y) < r * 1.4f || y > soil.shore(x) - 2 * r || soil.hollow(x, y) + soil.hollow(x - r, y) + soil.hollow(x + r, y) > 0) continue;
    beasts_.push_back({Worm, look(Worm, 0), x, y, r, any(0, 1), any(0.25f, 0.5f), any(-0.9f, 0.9f), any(4, 14) * u});
  }
  const auto swim = [&](Kind kind, int coat, float size, float speed) {
    const float x = any(0, w), reach = any(0.16f, 0.4f) * w + 60 * u, rise = any(20, 90) * u, high = soil.shore(x) + rise + size * 2;
    beasts_.push_back({kind, look(kind, coat), x, any(high, std::max(high, height_ - rise)), size, any(0, 1), speed * (any(0, 1) < 0.5f ? -1.f : 1.f), reach, rise});
  };
  for (int i = int(patch * 1.8f + 4); i > 0; --i) {
    const float size = 20 + 38 * std::pow(any(0, 1), 1.4f);
    swim(Koi, any(0, 1) < 0.45f ? 0 : int(any(0, 3.99f)), size * u, (14 + size * 0.55f) * u);
  }
  for (int i = int(patch * 0.35f + 2); i > 0; --i) {
    swim(Fry, 0, any(6, 9) * u, any(26, 44) * u);
    const Beast school = beasts_.back();
    for (int k = int(any(10, 20)); k > 0; --k) {
      Beast one = school;
      one.x += any(-58, 58) * u, one.y += any(-24, 24) * u, one.size *= any(0.7f, 1.1f), one.phase += any(-0.006f, 0.006f);
      beasts_.push_back(one);
    }
  }
  for (int i = int(patch * 0.18f + 2); i > 0; --i) {
    const float x = any(0.08f, 0.92f) * w, size = any(40, 76) * u, high = soil.shore(x) + size * 1.6f;
    beasts_.push_back({Jelly, look(Jelly, any(0, 1) < 0.5f ? 0 : 1), x, any(high, std::max(high, height_ - size * 1.6f)), size, any(0, 1), any(0.22f, 0.34f), any(10, 40) * u, any(14, 40) * u});
  }
  for (int i = int(patch * 4); i > 0; --i) {
    const float x = any(0, w), speed = any(18, 40) * u;
    for (int k = int(any(1, 5)); k > 0; --k) beasts_.push_back({Bubble, look(Bubble, 0), x + any(-8, 8) * u, height_, any(1.6f, 5) * u, any(0, 1), speed * any(0.9f, 1.1f), any(2, 7) * u, 0});
  }
}

int Creatures::look(Kind kind, int coat) const {
  int i = 0;
  while (poses_[size_t(i)].kind != kind || poses_[size_t(i)].coat != coat) ++i;
  return i;
}

const std::vector<uint32_t>& Creatures::paint(int pose) {
  const Pose& p = poses_[size_t(pose)];
  const float sizes[] = {kMole, kRabbit, 2.1f, kWorm, kKoi, 9, 8, kJelly, kTail}, size = sizes[p.kind];
  const float across[] = {2.4f, 2.3f, 9, 2.4f, 2.8f, 1.6f, 2.8f, 1.7f, 2.3f}, down[] = {1.4f, 1.3f, 7, 1.2f, 1.7f, 1, 2.8f, 3.6f, 1.9f};
  const float unit = p.kind == Tail ? unit_ / 2 : unit_;  // it is far off in murky water
  wide = int(size * across[p.kind] * unit) + 2, tall = int(size * down[p.kind] * unit) + 2;
  // The seed goes with the coat, so that nothing flickers between two poses.
  Portrait it(wide, tall, unit, uint32_t(p.kind * 10 + p.coat + 3), size);
  switch (p.kind) {
    case Mole: it.mole(p.turn); break;
    case Rabbit: it.rabbit(); break;
    case Ant: it.ant(p.turn); break;
    case Worm: it.worm(p.turn); break;
    case Koi: it.koi(p.coat, p.turn); break;
    case Fry: it.fry(); break;
    case Bubble: it.bubble(); break;
    case Jelly: it.jelly(p.coat, p.turn); break;
    case Tail: it.tail(p.turn); break;
  }
  pixels_ = it.take();
  if (size > 20 && p.kind != Tail) oil(pixels_, wide, tall, unit_, (p.kind == Worm ? 1.5f : 3) * unit_, 0.75f * unit_, uint32_t(p.kind * 10 + p.coat + 3));
  return pixels_;
}

// (c, d) is the way it goes; flip is -1 for one that has turned round and has to stay upright.
void Creatures::put(const Beast& b, int pose, float x, float y, float c, float d, float flip, float scale, float alpha) {
  seen_.push_back({float(b.look + pose), c * scale, d * scale, -d * flip * scale, c * flip * scale, x, y, alpha});
}

// Whoever stays in the water for a while will see that there is more in it. Once, for a few seconds.
void Creatures::tease(float t, float window_top, float window_bottom) {
  constexpr float kPass = 3.4f;
  const float high = window_bottom - window_top;
  if (due_ < 0) {
    if (window_bottom - soil_.shore(0) < high * 0.8f) return;
    due_ = t + 3.5f;
  }
  if (t < due_) {
    deep_ = window_bottom;
    if (window_bottom - soil_.shore(0) < high * 0.8f) due_ = std::max(due_, t + 1);  // it waits until it can be seen
    return;
  }
  const float p = (t - due_) / kPass;
  if (p >= 1) {
    due_ = t + 70;
    return;
  }
  // The rest of it is turning round, below the corner of the window; its tail swings past, always the same way round.
  const float size = 0.56f * std::clamp(width_ / unit_ / 1050, 0.5f, 1.25f), z = kTail * size * unit_;
  const float around = -2.3f + 3.1f * (0.6f * p + 0.4f * smooth(0, 1, p)), lean = around + 0.64f, c = std::cos(lean), d = std::sin(lean);
  const float x = -0.3f * z + (0.98f * c + 0.86f * d) * z, y = deep_ + 0.3f * z + (0.98f * d - 0.86f * c) * z;
  const float show = 0.72f, turn = part(0.9f + 0.55f * p) * kSweep, blend = part(turn);  // bent back at first, it whips round at the end
  const Beast it{Tail, look(Tail, 0), 0, 0, 0, 0, 0, 0, 0};
  // One pose melts into the next, since there are few of them.
  put(it, int(turn), x, y, c, d, 1, 2 * size, show);
  put(it, (int(turn) + 1) % kSweep, x, y, c, d, 1, 2 * size, show * blend);
}

const std::vector<Creatures::Sighting>& Creatures::at(float t, float top, float bottom, float window_top, float window_bottom) {
  seen_.clear();
  tease(t, window_top, window_bottom);
  for (const Beast& b : beasts_) {
    switch (b.kind) {
      case Mole:
      case Ant: {
        // There, a rest, back again, a rest.
        const std::vector<Soil::Point>& path = b.home->path;
        const float step = std::hypot(path[1].x - path[0].x, path[1].y - path[0].y), length = float(b.to - b.from) * step;
        const float walk = std::max(0.01f, length / b.speed), rest = b.kind == Mole ? 3.4f : 0.6f, round = 2 * (walk + rest);
        const float now = part(t / round + b.phase) * round;
        const bool back = now > walk + rest;
        const float leg = back ? now - walk - rest : now, gone = std::min(leg / walk, 1.f);
        const float at = float(b.from) + (back ? 1 - gone : gone) * float(b.to - b.from);
        const size_t i = std::min(size_t(at), path.size() - 2);
        const size_t j0 = i > 2 ? i - 2 : 0, j1 = std::min(path.size() - 1, i + 3);
        const float x = path[i].x + (path[i + 1].x - path[i].x) * (at - float(i)), y = path[i].y + (path[i + 1].y - path[i].y) * (at - float(i));
        if (y < top - b.size * 2 || y > bottom + b.size * 2) break;
        float dx = path[j1].x - path[j0].x, dy = path[j1].y - path[j0].y;
        const float far = std::max(0.01f, std::hypot(dx, dy)), way = back ? -1.f : 1.f;
        dx *= way / far, dy *= way / far;
        if (b.kind == Ant) {
          put(b, int(part(t * 3 + b.phase * 7) * 4), x, y + 1.5f * unit_ * std::sin(b.phase * 90), dx, dy, 1, 1, 0.95f);
          break;
        }
        const float sniff = leg > walk ? std::sin((leg - walk) * 9) * 0.03f * smooth(0, 0.4f, leg - walk) * smooth(rest, rest - 0.4f, leg - walk) : 0;
        const float turned = length < b.size ? 0 : smooth(walk + rest - 0.35f, walk + rest, leg), flip = dx < 0 ? -1.f : 1.f;
        const float c = std::cos(sniff) * dx - std::sin(sniff) * dy, d = std::sin(sniff) * dx + std::cos(sniff) * dy;
        put(b, leg > walk || length < b.size ? 0 : int(part(leg * b.speed / (b.size * 0.62f)) * kStep), x, y, c, d, flip, b.size / unit_ / kMole, 1);
        // Turning round, it is narrow for a moment.
        seen_.back().a *= 1 - 2 * turned, seen_.back().b *= 1 - 2 * turned;
        break;
      }
      case Rabbit: {
        if (b.y < top - b.size * 2 || b.y > bottom + b.size * 2) break;
        const float breath = 0.022f * std::sin(t * 1.7f), scale = b.size / unit_ / kRabbit;
        put(b, 0, b.x, b.y + b.size * (0.06f - 0.44f * breath), 1, 0, 1, scale, 1);
        seen_.back().a *= b.speed, seen_.back().d *= 1 + breath;
        break;
      }
      case Worm: {
        if (b.y < top - b.size * 2 || b.y > bottom + b.size * 2) break;
        const float creep = std::sin(t * 0.12f + b.phase * 6) * b.rise, c = std::cos(b.reach), d = std::sin(b.reach);
        put(b, int(part(t * b.speed + b.phase) * kWriggle), b.x + c * creep, b.y + d * creep, c, d, 1, b.size / unit_ / kWorm, 1);
        break;
      }
      case Koi:
      case Fry: {
        // A long figure of eight.
        const float a = t * b.speed / b.reach + b.phase * 2 * kPi, way = b.speed < 0 ? -1.f : 1.f;
        const float x = b.x + b.reach * std::sin(a), y = b.y + b.rise * std::sin(2 * a + b.phase * 40);
        if (y < top - b.size * 2 || y > bottom + b.size * 2 || x < -b.size * 2 || x > width_ + b.size * 2) break;
        float dx = b.reach * std::cos(a) * way, dy = 2 * b.rise * std::cos(2 * a + b.phase * 40) * way;
        const float far = std::max(0.01f, std::hypot(dx, dy)), roof = smooth(0, 60, (y - soil_.shore(std::clamp(x, 0.f, width_ - 1))) / unit_);
        // Behind words it is only a shadow, and small ones are far away.
        const float clear = 0.2f + 0.8f * smooth(0, 70, (soil_.away(x, y) - b.size * 0.5f) / unit_);
        const float near = b.kind == Koi ? smooth(4, 46, b.size / unit_) : 0.85f;
        put(b, b.kind == Koi ? int(part(t * (1.5f - b.size / unit_ / 80) + b.phase) * kSwim) : 0, x, y, dx / far, dy / far, 1, b.size / unit_ / (b.kind == Koi ? kKoi : 9), near * clear * roof);
        break;
      }
      case Jelly: {
        const float beat = part(t * b.speed + b.phase), x = b.x + b.reach * std::sin(t * 0.07f + b.phase * 9);
        const float y = b.y + b.rise * std::sin(t * 0.11f + b.phase * 7) - b.size * 0.07f * std::sin(beat * 2 * kPi);
        if (y < top - b.size * 2 || y > bottom + b.size * 2) break;
        const float lean = 0.12f * std::sin(t * 0.07f + b.phase * 9 + 1.6f);
        const float clear = std::min(soil_.away(x, y - b.size * 0.6f), soil_.away(x, y + b.size * 0.4f)) - b.size * 0.7f;
        put(b, int(beat * kPulse), x, y, std::cos(lean), std::sin(lean), 1, b.size / unit_ / kJelly, 0.16f + 0.8f * smooth(-10, 60, clear / unit_));
        break;
      }
      case Tail: break;
      case Bubble: {
        const float roof = soil_.shore(std::clamp(b.x, 0.f, width_ - 1)) + b.size, deep = height_ - roof;
        const float risen = part(t * b.speed / deep + b.phase), y = height_ - risen * deep;
        if (y < top - b.size * 2 || y > bottom + b.size * 2) break;
        const float x = b.x + b.reach * std::sin(t * 1.3f + b.phase * 50);
        put(b, 0, x, y, 1, 0, 1, b.size / unit_ / 8, smooth(1, 0.97f, risen) * (0.25f + 0.65f * smooth(0, 30, soil_.away(x, y) / unit_)));
        break;
      }
    }
  }
  return seen_;
}
