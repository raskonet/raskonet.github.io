#include "soil.h"

#include "oil.h"

namespace {
constexpr float kDeep = 0.64f;  // how far down the earth gives way to water
}

Soil::Soil(int width, int height, float unit, float surface, uint32_t seed, std::vector<Box> quiet)
    : Easel(width, height, unit, seed), quiet_(std::move(quiet)), cells_(int(float(width) / unit) + 1),
      rows_(int(float(height) / unit) + 1), hollow_(size_t(cells_) * rows_) {
  const float w = float(width), h = float(height), u = unit, phase = any(0, 900);
  for (int x = 0; x < width; ++x) {
    const float c = float(x) / u;
    surface_.push_back(surface + u * (26 * (noise(c / 170, phase + 5) - 0.5f) + 7 * (noise(c / 24, phase + 9) - 0.5f) + 3 * (noise(c / 6, phase + 2) - 0.5f)));
    shore_.push_back(h * kDeep + u * (150 * (noise(c / 230, phase) - 0.5f) + 54 * (noise(c / 60, phase + 7) - 0.5f) + 12 * (noise(c / 14, phase + 3) - 0.5f)));
  }
  const float deep = h * kDeep, patch = w * h / (u * u) / 100000;

  wreck();
  nest();
  burrow(Home::Rabbit, 0.1f, 0.4f);
  burrow(Home::Mole, 0.2f, 0.5f);
  burrow(Home::Mole, 0.45f, 0.75f);
  burrow(Home::Mole, 0.7f, 0.95f);

  // Flowers have fine roots: a haze of them, some that mean it, and a few that find the water.
  for (float x = any(0, 6) * u; x < w; x += any(4, 13) * u) root(x, 0, kPi / 2 + any(-0.8f, 0.8f), any(0.6f, 1.3f), any(40, 200), any(0, 90), 0);
  for (float x = any(0, 40) * u; x < w; x += any(36, 90) * u) root(x, 0, kPi / 2 + any(-0.5f, 0.5f), any(1.6f, 3.2f), any(260, 900), any(0, 170), 0);
  for (float x = any(20, 130) * u; x < w; x += any(150, 300) * u) root(x, 0, kPi / 2 + any(-0.2f, 0.2f), any(4.2f, 6.8f), deep / u * any(0.6f, 1.25f), any(0, 220), 0);
  // More of them come through the roof.
  for (float x = any(0, 40) * u; x < w; x += any(9, 60) * u) root(x, shore(x) - any(60, 150) * u, kPi / 2 + any(-0.5f, 0.5f), any(0.8f, 2.6f), any(140, 380), any(0, 120), 80);
  std::sort(twigs_.begin(), twigs_.end(), [](const Twig& a, const Twig& b) { return a.when < b.when; });

  // Stones lie in loose drifts. One that touches another is left out.
  std::vector<Thing> laid;
  if (boat_ > 0) laid.push_back({Boat, stuck_.x, stuck_.y, boat_, any(-0.3f, -0.17f), stuck_.y + boat_, {}});
  const auto lay = [&](Kind kind, float x, float y, float r, float angle, Colour c) {
    for (const Thing& q : laid)
      if (std::hypot(q.x - x, q.y - y) < q.size + r) return;
    laid.push_back({kind, x, y, r, angle, y + r * 1.4f, c});
  };
  for (int i = int(patch * 0.5f); i > 0; --i) {
    const float x = any(0, w), y = any(0.45f, 1) * deep, r = any(12, 30) * u;
    if (y < shore(x) - r && away(x, y) > r && hollow(x, y) == 0) lay(Shell, x, y, r, any(0, 6), mix({128, 102, 84}, {104, 88, 84}, any(0, 1)));
  }
  for (int i = int(patch * 60); i > 0; --i) {
    const float x = any(0, w), y = any(0, h), drift = noise(x / u / 150 + 30, y / u / 110 + 60), under = y - shore(x);
    const bool falling = under > 0;  // some of the roof has come loose
    if (falling ? under > 130 * u * any(0, 1) * any(0, 1) : any(0.42f, 1.1f) > drift) continue;
    const float r = (1.2f + (falling ? 6 : 17) * std::pow(any(0, 1), 5.f)) * u;
    if (y < surface_[size_t(x)] + 14 * u + r || (!falling && under > -r) || hollow(x, y) > 0 || away(x, y) < r + 4 * u) continue;
    lay(Stone, x, y, r, any(-0.6f, 0.6f), lit(mix(mix({124, 92, 74}, {108, 96, 92}, any(0, 1)), {130, 74, 56}, any(0, 0.6f)), any(0.62f, 1) * (1 - 0.3f * y / deep)));
  }
  things_.insert(things_.end(), laid.begin(), laid.end());

  // Turf, so that the flowers stand in something.
  for (float x = 0; x < w; x += any(1.2f, 3.4f) * u) {
    const float tuft = noise(x / u / 34, phase), dry = any(0, 1);
    const float y = surface_[size_t(x)] + any(1, 9) * u;
    things_.push_back({Blade, x, y, (7 + 40 * tuft * tuft + any(0, 9)) * u, any(-0.55f, 0.55f), y + 20 * u, lit(mix({74, 98, 58}, {150, 132, 72}, dry * dry * 0.8f), any(0.55f, 1.05f))});
  }
  std::sort(things_.begin(), things_.end(), [](const Thing& a, const Thing& b) { return a.bottom < b.bottom; });
}

float Soil::hollow(float x, float y) const {
  const int i = std::clamp(int(x / unit_), 0, cells_ - 1), j = std::clamp(int(y / unit_), 0, rows_ - 1);
  return float(hollow_[size_t(j) * cells_ + i]) / 255;
}

float Soil::away(float x, float y) const {
  float near = 1e9f;
  for (const Box& b : quiet_)
    near = std::min(near, std::hypot(std::max({b.x0 - x, x - b.x1, 0.f}), std::max({b.y0 - y, y - b.y1, 0.f})));
  return near;
}

void Soil::dig(float x, float y, float radius) {
  x /= unit_, y /= unit_, radius /= unit_;
  const int reach = int(radius) + 5, cx = int(x), cy = int(y);
  for (int j = std::max(0, cy - reach); j <= std::min(rows_ - 1, cy + reach); ++j)
    for (int i = std::max(0, cx - reach); i <= std::min(cells_ - 1, cx + reach); ++i) {
      const float far = std::hypot(float(i) - x, float(j) - y) + 0.5f * radius * (noise(float(i) / 19, float(j) / 13) - 0.5f);
      uint8_t& cell = hollow_[size_t(j) * cells_ + i];
      cell = std::max(cell, uint8_t(255 * smooth(radius * 1.12f, radius * 0.66f, far)));
    }
}

std::vector<Soil::Point> Soil::tunnel(float x, float y, float angle, float radius, float length) {
  const float step = 6 * unit_, level = std::cos(angle) < 0 ? kPi : 0;
  std::vector<Point> path;
  float bend = 0;
  for (float gone = 0; gone < length; gone += step) {
    bend = bend * 0.9f + any(-0.012f, 0.012f);
    angle += bend + (level - angle) * 0.03f;
    x += std::cos(angle) * step, y += std::sin(angle) * step;
    if (y > shore(x) - radius * 2.5f || y < surface(x) + radius * 2.5f) break;
    if (std::hypot(x - stuck_.x, y - stuck_.y) < boat_ * 1.12f + radius) break;
    dig(x, y, radius * (1 - 0.8f * std::pow(gone / length, 6.f)));
    path.push_back({x, y});
  }
  return path;
}

// Somewhere roomy between two depths, with a way in and a way out.
void Soil::burrow(Home::Kind kind, float from, float to) {
  float x = 0, y = 0, best = 0;
  for (int i = 0; i < 200; ++i) {
    const float ax = any(0.05f, 0.95f) * float(width_), ay = any(from, to) * float(height_) * kDeep;
    float room = std::min({away(ax, ay) / unit_, (shore(ax) - ay) / unit_ - 30, (ay - surface(ax)) / unit_ - 20, ax / unit_, (float(width_) - ax) / unit_, 78 + any(0, 30)});
    if (boat_ > 0) room = std::min(room, (std::hypot(ax - stuck_.x, ay - stuck_.y) - boat_ * 1.1f) / unit_ - 20);
    for (const Home& q : homes_) room = std::min(room, std::hypot(q.path[q.middle].x - ax, q.path[q.middle].y - ay) / unit_ - 150);
    if (room > best) best = room, x = ax, y = ay;
  }
  if (best < 34) return;  // a narrow page may have no room to live in
  const float size = std::min(best * 0.66f, kind == Home::Mole ? 50.f : 46.f) * unit_, bore = size * (kind == Home::Mole ? 0.56f : 0.44f);
  for (float i = -0.5f; i <= 0.51f; i += 0.1f) dig(x + i * size, y - size * 0.08f, size * 0.74f);
  std::vector<Point> path = tunnel(x, y, kPi + any(-0.25f, 0.35f), bore, any(240, 560) * unit_);
  std::reverse(path.begin(), path.end());
  const size_t middle = path.size();
  path.push_back({x, y});
  for (const Point& p : tunnel(x, y, any(-0.35f, 0.25f), bore, any(240, 560) * unit_)) path.push_back(p);
  homes_.push_back({kind, size, middle, std::move(path)});
}

// A boat, a long way down. Nobody knows.
void Soil::wreck() {
  float best = 0;
  for (int i = 0; i < 500; ++i) {
    const float x = any(0.04f, 0.96f) * float(width_), y = any(0.42f, 0.88f) * float(height_) * kDeep;
    const float room = std::min({away(x, y), shore(x) - y - 60 * unit_, x + 14 * unit_, float(width_) - x + 14 * unit_, 215 * unit_});
    if (room > best) best = room, stuck_ = {x, y};
  }
  if (best < 56 * unit_) return;
  boat_ = best * 0.9f;
  lamp_ = {stuck_.x - boat_ * 0.36f, stuck_.y + boat_ * 0.14f};
}

// Ants: rooms strung on a winding shaft, some with eggs in them.
void Soil::nest() {
  float x = 0, y = 0, best = 0;
  for (int i = 0; i < 160; ++i) {
    const float ax = any(0.05f, 0.95f) * float(width_), ay = any(0.08f, 0.6f) * float(height_) * kDeep;
    if (ay < surface(ax) + 30 * unit_ || std::hypot(ax - stuck_.x, ay + 80 * unit_ - stuck_.y) < boat_ + 130 * unit_) continue;
    const float room = std::min({away(ax, ay), away(ax, ay + 80 * unit_), away(ax, ay + 160 * unit_), ax, float(width_) - ax, 80 * unit_ + any(0, 40) * unit_});
    if (room > best) best = room, x = ax, y = ay;
  }
  if (best < 44 * unit_) return;
  Home home{Home::Ants, 2.1f * unit_, 0, {}};
  const auto walk = [&](float x1, float y1, float radius) {
    const Point from = home.path.empty() ? Point{x, y} : home.path.back();
    const int steps = std::max(2, int(std::hypot(x1 - from.x, y1 - from.y) / (4 * unit_)));
    const float bow = any(-6, 6) * unit_;
    for (int i = 0; i <= steps; ++i) {
      const float t = float(i) / float(steps);
      home.path.push_back({from.x + (x1 - from.x) * t, from.y + (y1 - from.y) * t + bow * std::sin(kPi * t)});
      if (radius > 0) dig(home.path.back().x, home.path.back().y, radius);
    }
  };
  for (int level = 0; level < 5; ++level) {
    x += any(-20, 20) * unit_, y += 34 * unit_;
    walk(x, y, 5 * unit_);
    const float rx = x + (level % 2 ? 1.f : -1.f) * any(30, 42) * unit_, ry = y + any(2, 10) * unit_;
    walk(rx, ry, 4.5f * unit_);
    for (float i = -1; i <= 1; i += 0.2f) dig(rx + i * 13 * unit_, ry - 2 * unit_, 10 * unit_ * std::sqrt(1.3f - i * i));
    if (level % 2)
      for (int i = 0; i < 8; ++i) things_.push_back({Egg, rx + any(-14, 14) * unit_, ry + any(2, 6) * unit_, any(2, 3) * unit_, any(-0.6f, 0.6f), ry + 12 * unit_, {226, 206, 180}});
    walk(x, y, 0);
  }
  homes_.push_back(std::move(home));
}

Soil::Colour Soil::ground(float x, float y) const {
  const float cx = x / unit_, cy = y / unit_, edge = shore(x);
  if (y >= edge) {
    // The light is at the core, so it comes from below, in shafts.
    const float under = (y - edge) / unit_, up = (float(height_) - y) / unit_, off = (x - float(width_) / 2) / unit_;
    const float fan = off / (up + 190), core = std::sqrt(off * off * 0.45f + (up + 60) * (up + 60));
    const float ray = noise(fan * 7 + 50, 3 + up / 900) * 0.6f + noise(fan * 19 + 90, 8 + up / 700) * 0.4f;
    const float sink = 1 - (float(height_) - y) / (float(height_) - edge);
    Colour c = mix({8, 30, 42}, {13, 74, 86}, smooth(0, 0.8f, sink));
    c = lit(c, 0.78f + 0.5f * ray + 0.1f * (noise(cx / 120, cy / 40) - 0.5f));
    c = mix(c, {74, 176, 160}, 0.75f * smooth(460, 120, core) * (0.45f + 0.8f * ray));
    c = mix(c, {255, 232, 170}, smooth(290, 40, core) * (0.7f + 0.3f * ray));
    return lit(c, 0.55f + 0.45f * smooth(0, 90, under));
  }
  // Depths run into each other, so that nowhere is a line. The earth is folded slowly into itself.
  const float turn = 2.4f * noise(cx / 240, cy / 190), fold = noise(cx / 150 + turn, cy / 74 - turn);
  const float v = (y - surface(x)) / (edge - surface(x)) + 0.16f * (fold - 0.5f);
  constexpr Colour kDepths[] = {{58, 36, 28}, {76, 45, 34}, {72, 41, 34}, {56, 34, 32}, {40, 27, 30}, {27, 21, 28}};
  const float at = std::clamp(v, 0.f, 0.999f) * 5;
  const int k = int(at);
  Colour c = mix(kDepths[k], kDepths[k + 1], at - float(k));
  const float clod = noise(cx / 34 + turn, cy / 21), vein = std::abs(noise(cx / 58 + turn * 2, cy / 30 + turn) - 0.5f);
  c = lit(c, 0.785f + 0.3f * fold + 0.16f * clod - 0.07f * smooth(0.07f, 0, vein));
  c = lit(c, 1 - 0.36f * smooth(46, 0, (y - surface(x)) / unit_));  // the damp under the turf
  if (const float open = hollow(x, y); open > 0) {
    const float floor = hollow(x, y - 6 * unit_) - hollow(x, y + 6 * unit_);
    c = mix(lit(c, 1 + 0.42f * std::max(-0.7f, floor)), {21, 13, 15}, open * (0.88f - 0.36f * std::max(0.f, floor)));
  }
  if (boat_ > 0) {  // someone left a lamp on
    const float far = std::hypot(x - lamp_.x, y - lamp_.y) / boat_, glow = std::max(0.f, 1 - far / 1.25f);
    c = {c.r + 96 * glow * glow, c.g + 50 * glow * glow, c.b + 16 * glow * glow};
  }
  return mix(c, {17, 40, 48}, 0.6f * smooth(120, 0, (edge - y) / unit_));  // the water has been at the roof
}

// Feels its way down, choosing at each step the easiest of a few directions. The thick ones go around words.
void Soil::root(float x, float y, float angle, float width, float length, float late, float faint) {
  if (y == 0) y = surface(x) + 2 * unit_;
  const float step = (width < 1.5f ? 6 : 8) * unit_, full = width, berth = any(10, 60) * unit_;
  const Colour pale = mix({186, 142, 108}, {138, 98, 78}, any(0, 1));
  const int grain = int(any(0, 9000));
  float drift = any(-0.5f, 0.5f), when = 0, before = width;
  for (float gone = 0; gone < length; gone += step / unit_) {
    drift = drift * 0.93f + any(-0.12f, 0.12f);
    float best = 1e9f, turn = 0;
    for (int i = -4; i <= 4; ++i) {
      const float a = angle + float(i) * 0.09f, off = a - kPi / 2 - drift;
      float cost = off * off * 0.5f + float(i * i) * 0.012f + 9 * std::max(0.f, std::abs(a - kPi / 2) - 0.95f);
      if (full > 3.5f)
        for (float far : {20.f, 60.f, 120.f}) {
          const float ax = x + std::cos(a) * far * unit_, ay = y + std::sin(a) * far * unit_;
          for (const Box& b : quiet_)  // unless they are too wide to be worth it
            if (ay > b.y0 - berth && ay < b.y1 + berth && std::min(ax - b.x0, b.x1 - ax) > -berth && std::min(x - b.x0, b.x1 - x) < 200 * unit_)
              cost += 40 / far;
        }
      if (cost < best) best = cost, turn = float(i) * 0.09f;
    }
    const float was = angle;
    angle += turn + any(-0.05f, 0.05f);
    const float x1 = x + std::cos(angle) * step, y1 = y + std::sin(angle) * step;
    if (y1 < 0 || y1 > shore(x1) + (50 + 90 * full) * unit_) return;  // the longest hang in the water
    const float left = 1 - gone / length;
    before = width, width = full * std::pow(left, 0.75f);
    when = std::max(when, std::max(y, y1) + late * unit_);
    const float open = hollow(x1, y1) > 0.5f ? 0.55f : 1;  // where it crosses a tunnel it is in the dark
    const float show = (0.2f + 0.8f * smooth(0, 46, away(x1, y1) / unit_)) * (faint > 0 ? smooth(0, faint, gone) : 1);
    // It goes through thin, and thickens afterwards.
    for (const float part : {0.3f, 0.65f, 1.f})
      if (part == 1 || full > 1.5f)
        twigs_.push_back({x, y, x1, y1, was, angle, before * part * unit_, width * part * unit_, when + (part - 0.3f) * 130 * unit_, gone, show, grain, lit(pale, (0.5f + 0.5f * left) * open * (1 - 0.3f * y / (float(height_) * kDeep)))});
    x = x1, y = y1;
    if (full > 1.5f && any(0, 1) < 0.13f)
      root(x, y, angle + (any(0, 1) < 0.5f ? -1.f : 1.f) * any(0.4f, 1), std::max(0.6f, width * any(0.3f, 0.6f)), (length - gone) * any(0.15f, 0.5f), (when - y) / unit_, 0);
  }
}

// The next few rows, then loose strokes: crumbs in the earth, long slow ones in the water.
void Soil::strip() {
  const int from = row_;
  row_ = std::min(height_, row_ + std::max(1, int(8 * unit_)));
  for (int y = from; y < row_; ++y)
    for (int x = 0; x < width_; ++x) {
      const float cover = std::clamp(float(y) - surface(float(x)) + 0.5f, 0.f, 1.f);
      if (cover == 0) continue;
      const Colour c = ground(float(x), float(y));
      const auto ink = [](float v) { return uint32_t(std::clamp(v + 0.5f, 0.f, 255.f)); };
      pixels_[size_t(y) * width_ + x] = uint32_t(cover * 255) << 24 | ink(c.b) << 16 | ink(c.g) << 8 | ink(c.r);
    }
  for (float x = any(-10, 0) * unit_; x < float(width_);) {
    const float y = float(row_) - any(9, 17) * unit_, start = x;
    const bool wet = y > shore(x);
    x += (wet ? any(24, 90) : any(6, 26)) * unit_;
    if (wet) {
      const float length = any(60, 190) * unit_, width = any(3, 8) * unit_, bow = any(-4, 4) * unit_;
      bool dry = false;
      for (int i = 0; i <= 8; ++i) dry |= y - 9 * unit_ < shore(start + length * float(i) / 8);
      if (dry) continue;
      const Colour ink = lit(ground(start + length / 2, y), any(0.95f, 1.07f));
      brush([&](float t, float s) { return Vec{start + length * t, y + s * width / 2 * std::sqrt(std::max(0.f, std::sin(kPi * t))) + bow * std::sin(kPi * t), 1}; },
            length, width, ink, ink, 0.03f);
    } else if (y > surface(start) + 6 * unit_ && y < shore(start) - 5 * unit_) {
      // A crumb, with its own small light and shadow.
      const float r = (0.6f + 2.1f * std::pow(any(0, 1), 3.f)) * unit_, light = any(0.86f, 1.32f);
      const Colour c = ground(start, y);
      dab(start + r * 0.3f, y + r * 0.6f, r, lit(c, 0.68f), 0.7f);
      dab(start, y, r, lit(c, light), 0.85f);
      if (r > 1.6f * unit_) dab(start - r * 0.3f, y - r * 0.35f, r * 0.45f, lit(c, light * 1.18f), 0.7f);
    }
  }
}

void Soil::stone(const Thing& p) {
  const float c = std::cos(p.angle), d = std::sin(p.angle), r = p.size, flat = p.kind == Egg ? 0.66f : any(0.62f, 0.9f), a = any(-1, 1), b = any(-1, 1), e = any(-1, 1);
  const float rough = p.kind == Egg ? 0 : 1;
  const auto inside = [&](float x, float y, float& u, float& v) {  // 0 in the middle, 1 at the rim
    u = (x * c + y * d) / r, v = (y * c - x * d) / (r * flat);
    const float far = std::sqrt(u * u + v * v) + 1e-6f, m = u / far, n = v / far, m2 = m * m - n * n, n2 = 2 * m * n;
    return far / (1 + rough * (0.08f * (a * m2 + b * n2) + 0.07f * (b * (m * m2 - n * n2) + e * (n * m2 + m * n2)) + 0.03f * (e * (m2 * m2 - n2 * n2) + a * 2 * m2 * n2)));
  };
  const Colour dark = lit(ground(p.x, p.y), 0.42f);
  for (int y = int(p.y - r * 1.4f); y <= int(p.y + r * 1.7f); ++y)
    for (int x = int(p.x - r * 1.5f); x <= int(p.x + r * 1.6f); ++x) {
      float u, v;
      const float shade = inside(float(x) - p.x - r * 0.1f, float(y) - p.y - r * 0.2f, u, v);
      if (shade < 1.25f) dab(float(x), float(y), 0.3f, dark, 0.8f * smooth(1.25f, 0.8f, shade));
      const float q = inside(float(x) - p.x, float(y) - p.y, u, v), cover = std::clamp((1 - q) * r * flat + 0.5f, 0.f, 1.f);
      if (cover == 0) continue;
      const float bend = q * q, nx = (u * c - v * d) * bend, ny = (u * d + v * c) * bend;
      const float spots = rough * (0.2f * (noise(u * 3 + p.x, v * 3 + p.y) - 0.5f) + 0.16f * (noise(u * 9 + p.y, v * 9) - 0.5f));
      dab(float(x), float(y), 0.4f, lit(p.colour, std::max(0.22f, 0.76f - 0.32f * nx - 0.5f * ny - 0.16f * bend + spots)), cover);
    }
}

// An ammonite: a tube wound around itself, ribbed, each turn a little over twice the last.
void Soil::shell(const Thing& p) {
  constexpr float kTurns = 3.4f;
  const float way = any(0, 1) < 0.5f ? -1.f : 1.f;
  const auto coil = [&](float grow, float down, bool shade) {
    return [=](float t, float s) {
      t = std::min(1.f, t / 0.95f);  // the brush lifts early, and the mouth is a clean edge
      const float a = t * kTurns * 2 * kPi, r = p.size * std::pow(0.44f, (1 - t) * kTurns);
      const float mid = r * 0.71f, wide = r * 0.29f * grow, far = mid + s * wide, q = p.angle + way * a;
      const float nx = std::cos(q) * s, ny = std::sin(q) * s;
      const float rib = 1 + 0.2f * std::sin(a * 6.5f - s * s * 1.6f);
      const float light = (0.42f - 0.36f * nx - 0.5f * ny + 0.45f * std::sqrt(std::max(0.f, 1 - s * s))) * rib;
      return Vec{p.x + std::cos(q) * far, p.y + std::sin(q) * far + down, shade ? 1 : std::max(0.18f, light)};
    };
  };
  const Colour dark = lit(ground(p.x, p.y), 0.4f);
  const float length = p.size * 11;
  brush(coil(1.15f, 2 * unit_, true), length, p.size * 0.66f, dark, dark, 0.04f);
  brush(coil(1, 0, false), length, p.size * 0.58f, lit(p.colour, 0.85f), p.colour, 0.07f);
}

// Down by the stern, mast broken, and its lamp still lit.
void Soil::boat(const Thing& p) {
  const float z = p.size, c = std::cos(p.angle), d = std::sin(p.angle);
  const auto at = [&](float u, float v) { v += 0.3f; return Vec{p.x + (u * c - v * d) * z, p.y + (u * d + v * c) * z, 1}; };
  const auto rail = [](float u) { return -0.1f - 0.1f * u * u - 0.1f * std::max(0.f, u) * u; };
  const auto hull = [&](float u, float w) {  // w: 0 at the rail, 1 at the keel
    const float depth = 0.06f + 0.36f * (1 - std::pow(std::abs(u), 3.4f));
    return at(u * (1 - (u > 0 ? 0.17f : 0.07f) * w * u * u), rail(u) + depth * w);
  };
  const auto pole = [&](float u0, float v0, float u1, float v1, float wide, Colour ink, float sag = 0) {
    const Vec a = at(u0, v0), b = at(u1, v1);
    const float dx = b.x - a.x, dy = b.y - a.y, length = std::hypot(dx, dy), half = std::max(0.5f * unit_, wide * z / 2);
    brush([=](float t, float s) { return Vec{a.x + dx * t - dy / length * s * half, a.y + dy * t + dx / length * s * half + sag * z * std::sin(kPi * t), 0.85f - 0.35f * s}; }, length, half * 2, ink, ink, 0.14f);
  };
  // The hollow it lies in.
  const Vec middle = at(0, 0.05f);
  for (float r = 1.12f; r > 0.3f; r -= 0.04f)
    for (float a = 0; a < 2 * kPi; a += 0.05f) {
      const float x = middle.x + std::cos(a) * r * z * 0.98f, y = middle.y + std::sin(a) * r * z * 0.36f;
      dab(x, y, z * 0.03f, lit(ground(x, y), 0.45f), 0.07f + 0.1f * (1.12f - r));
    }

  const Colour wood{128, 88, 60}, old{92, 62, 46}, rope{150, 124, 90};
  // What is left of the sail, on what is left of the mast.
  pole(0.16f, -0.1f, 0.05f, -0.98f, 0.042f, wood);
  pole(0.05f, -0.98f, 0.075f, -1.06f, 0.016f, wood);
  pole(0.03f, -1.03f, 0.05f, -0.96f, 0.014f, wood);
  pole(0.11f, -0.36f, 0.84f, -0.24f, 0.026f, old);
  brush([&](float t, float s) {
    const float w = (s + 1) / 2, tear = 0.1f * std::sin(w * 17 + 2) + 0.05f * std::sin(w * 41);
    const float u = 0.055f + 0.05f * w + (0.58f - 0.08f * w + tear) * t * w, v = -0.9f + 0.55f * w + 0.1f * t * w;
    Vec q = at(u, v + 0.035f * std::sin(t * 7 + w * 4));
    q.z = 0.62f + 0.3f * std::sin(t * 9 - w * 5) - 0.12f * t;
    return q;
  }, z * 0.55f, z * 0.6f, {196, 174, 140}, {158, 128, 104}, 0.08f);
  pole(0.06f, -0.93f, 0.93f, -0.27f, 0.006f, rope, 0.05f);
  pole(0.06f, -0.93f, -0.9f, -0.2f, 0.006f, rope, 0.09f);

  // The cabin, with someone's light in it.
  const auto wall = [&](float u0, float u1, float v0, float v1, Colour base, Colour tip, float light) {
    brush([&](float t, float s) { Vec q = at(u0 + (u1 - u0) * t, v0 + (v1 - v0) * (s + 1) / 2); q.z = light * (1 - 0.1f * std::sin((s + 1) * 12)); return q; }, (u1 - u0) * z, (v1 - v0) * z, base, tip, 0.12f);
  };
  wall(-0.62f, -0.12f, -0.4f, -0.06f, {176, 146, 108}, {120, 92, 72}, 0.86f);
  wall(-0.67f, -0.07f, -0.46f, -0.4f, {132, 56, 42}, {96, 42, 36}, 1);
  for (const float u : {-0.52f, -0.31f}) {
    wall(u - 0.015f, u + 0.135f, -0.35f, -0.17f, old, old, 0.6f);
    wall(u, u + 0.12f, -0.335f, -0.185f, {255, 226, 150}, {255, 186, 92}, 1);
    pole(u + 0.06f, -0.335f, u + 0.06f, -0.185f, 0.01f, old);
  }

  // Planks, the paint coming off them.
  brush([&](float t, float s) { Vec q = hull(t * 2 / 0.95f - 1, (s + 1) / 2); q.z = 1; return q; }, z * 2, z * 0.44f, {30, 18, 18}, {24, 15, 17}, 0.05f);
  constexpr Colour kPaint[] = {{206, 184, 148}, {62, 118, 118}, {54, 104, 108}, {48, 90, 98}, {142, 58, 42}, {112, 46, 38}, {84, 40, 36}};
  for (int k = 0; k < 7; ++k)
    brush([&](float t, float s) {
      const float u = std::min(1.f, t * 2 / 0.95f - 1), w = (float(k) + 0.5f + s * 0.43f) / 7;
      Vec q = hull(u, w);
      q.z = (1.08f - 0.6f * w - 0.12f * s) * (0.86f + 0.22f * u);
      return q;
    }, z * 2, z * 0.055f, kPaint[k], lit(kPaint[k], 0.86f), 0.13f);
  for (int i = 0; i < 90; ++i) {
    const float u = any(-0.95f, 0.95f), w = any(0.04f, 0.98f), length = any(0.02f, 0.11f);
    const Colour ink = lit(any(0, 1) < 0.7f ? wood : Colour{168, 84, 44}, any(0.45f, 1) * (1.05f - 0.5f * w));
    for (float t = 0; t < 1; t += 0.06f) {
      const Vec q = hull(std::min(1.f, u + length * t), w);
      dab(q.x, q.y, z * 0.008f, ink, 0.55f);
    }
  }
  // Stove in, and the earth has come aboard.
  for (int i = 0; i < 260; ++i) {
    const float a = any(0, 2 * kPi), r = std::sqrt(any(0, 1)) * (0.8f + 0.2f * std::sin(a * 5));
    const Vec q = hull(0.42f + std::cos(a) * r * 0.15f, 0.56f + std::sin(a) * r * 0.27f);
    dab(q.x, q.y, z * 0.016f, {17, 11, 13}, 0.9f);
  }
  for (int i = 0; i < 7; ++i) {
    const float u = 0.3f + 0.04f * float(i), w = i % 2 ? 0.33f : 0.79f;
    const Vec a = hull(u, w), b = hull(u + any(-0.02f, 0.03f), w + (i % 2 ? 0.13f : -0.12f) * any(0.5f, 1.1f));
    for (float t = 0; t <= 1; t += 0.05f) dab(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, z * 0.014f * (1.1f - t), lit(wood, 0.9f), 0.9f);
  }
  // The lamp at the stern.
  pole(-0.86f, -0.16f, -0.88f, -0.52f, 0.02f, old);
  pole(-0.88f, -0.51f, -0.77f, -0.53f, 0.014f, old);
  const Vec lamp = at(-0.77f, -0.45f);
  for (float r = 0.2f; r > 0.02f; r -= 0.012f) dab(lamp.x, lamp.y, r * z, {255, 176, 84}, 0.045f);
  dab(lamp.x, lamp.y, 0.036f * z, {255, 214, 130}, 1);
  dab(lamp.x, lamp.y, 0.018f * z, {255, 248, 220}, 1);
  // Its anchor, let down to nothing.
  const Vec hawse = hull(0.88f, 0.25f);
  for (int i = 0; i < 26; ++i) {
    const float t = float(i) / 25;
    dab(hawse.x + 0.07f * z * std::sin(t * 2.5f), hawse.y + t * 0.52f * z, z * (i % 2 ? 0.013f : 0.009f), lit({120, 108, 104}, i % 2 ? 0.9f : 0.55f), 0.95f);
  }
  const float ax = hawse.x + 0.07f * z * std::sin(2.5f), ay = hawse.y + 0.52f * z;
  for (float t = 0; t <= 1; t += 0.03f) dab(ax, ay + 0.2f * z * t, z * 0.014f, {112, 98, 94}, 0.95f);
  for (float a = 0.15f; a < kPi - 0.15f; a += 0.05f) dab(ax + std::cos(a) * 0.11f * z, ay + 0.1f * z + std::sin(a) * 0.1f * z, z * 0.014f, {104, 88, 84}, 0.95f);
  for (float t = -1; t <= 1; t += 0.06f) dab(ax + 0.06f * z * t, ay + 0.04f * z, z * 0.011f, {112, 98, 94}, 0.95f);
}

void Soil::varnish() { oil(pixels_, width_, height_, unit_, 11 * unit_, 1.375f * unit_, random_); }

void Soil::twig(const Twig& p) {
  const float width = std::max(p.width0, p.width1), length = std::hypot(p.x1 - p.x0, p.y1 - p.y0) * 1.12f;
  const float hair = std::clamp(width * 0.12f, 0.5f, 1.1f * unit_);
  const int hairs = std::max(1, int(std::ceil(width / hair * 0.8f))), steps = std::max(2, int(length / (hair * 1.1f)));
  const Colour behind = ground((p.x0 + p.x1) / 2, (p.y0 + p.y1) / 2);
  for (int i = 0; i <= steps; ++i) {
    const float t = float(i) / float(steps) * 1.12f, a = p.angle0 + (p.angle1 - p.angle0) * std::min(1.f, t), nx = -std::sin(a), ny = std::cos(a);
    const float w = std::max(0.f, (p.width0 + (p.width1 - p.width0) * t) / 2 - hair * 0.5f), x = p.x0 + (p.x1 - p.x0) * t, y = p.y0 + (p.y1 - p.y0) * t;
    for (int k = 0; k < hairs; ++k) {
      const float s = hairs > 1 ? -1 + 2 * float(k) / float(hairs - 1) : 0;
      const float bark = 0.26f * (noise((p.along + t * 8) / 19, s * 2.6f + float(p.grain)) - 0.5f);
      const float light = hairs > 1 ? 0.42f - 0.42f * (nx * 0.75f + ny * 0.5f) * s + 0.5f * std::sqrt(1 - s * s * 0.96f) : 0.8f;
      dab(x + nx * s * w, y + ny * s * w, hair, mix(behind, lit(p.colour, light + bark), p.show), std::min(0.9f, 0.45f + width * 0.3f / unit_));
    }
  }
}

bool Soil::grow(float front) {
  top_ = 1e9f, bottom_ = 0;
  if (row_ < height_) front = std::min(front, float(row_) - 260 * unit_);
  for (int i = 0; i < 40; ++i) {
    if (grown_ == twigs_.size() || twigs_[grown_].when > front) return false;
    const Twig& p = twigs_[grown_++];
    const float reach = p.width0 + 3 * unit_;
    top_ = std::min(top_, std::min(p.y0, p.y1) - reach), bottom_ = std::max(bottom_, std::max(p.y0, p.y1) + reach);
    twig(p);
  }
  return true;
}

int Soil::paint() {
  // Strokes of the next strip reach back up a little, so things wait until they are out of the way.
  const bool ready = next_ < things_.size() && things_[next_].bottom + 24 * unit_ <= float(row_);
  if (row_ < height_ && !ready) {
    strip();
    return row_;
  }
  if (next_ == things_.size()) return 0;
  const Thing p = things_[next_++];
  switch (p.kind) {
    case Stone:
    case Egg: stone(p); break;
    case Shell: shell(p); break;
    case Boat: boat(p); break;
    case Blade: {
      const float lean = p.angle * p.size, wide = any(0.9f, 2) * unit_;
      brush([&](float t, float s) { return Vec{p.x + lean * t * t + s * wide / 2 * (1 - 0.8f * t), p.y - p.size * t * (1 - 0.18f * std::abs(p.angle) * t), 1 - 0.2f * s}; },
            p.size, wide, lit(p.colour, 0.32f), p.colour, 0.1f);
      break;
    }
  }
  return next_ == things_.size() && row_ == height_ ? 0 : row_;
}
