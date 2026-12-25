// The page: a kolam that computes. Every dot is a cell of Conway's Game of Life, every flower a living one,
// and the line turns back wherever life meets none. The rule is a gate netlist, read and checked by smtc.
// The browser only hands over time, size and touches, and copies the pixels out.
#include <algorithm>
#include <cstdlib>
#include <istream>
#include <iterator>
#include <optional>
#include <sstream>
#include <stdexcept>

#include "creatures.h"
#include "flower.h"
#include "kolam.h"
#include "life.h"
#include "meadow.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

namespace {

constexpr char kRule[] = {
#embed "life.blif"
    , 0};
constexpr int kSize = 10, kSide = 2 * kSize + 1;  // the dots in sight; the garden goes on without end
constexpr float kDraw = 5200, kStep = 2600, kChange = 1100;  // ms: the first line, one step, its movement
constexpr float kRadius = 0.6f;                              // of a flower, in dots
constexpr int kStages = 14, kLeans = 3;                      // pictures kept of each flower
constexpr int kOld = 3;                                      // steps before a frangipani is a marigold

// Seeds with all the symmetries of a square, each bit eight dots at once: (0,0) (1,0) (1,1) (2,0) ... (3,3).
constexpr int kSeeds[] = {333, 995, 721, 983};

struct Plant {
  int age = 0;  // steps alive; 0 is bare ground
  float white = 0, gold = 0;            // how far each flower is open now
  float white_from = 0, gold_from = 0;  // and when the step began
  float white_to() const { return age > 0 && age < kOld ? 1 : 0; }
  float gold_to() const { return age >= kOld ? 1 : 0; }
};

Rule rule;
Garden garden;
std::vector<Garden> past;  // enough to notice when the garden repeats itself
int seed = 0, rest = 0;
Plant plants[kSide][kSide];
Kolam kolam(kSize), before(kSize), after(kSize);
Kolam poured(kSize);  // the bends the flour on the floor was laid with
bool swept = true;    // no flour yet
std::vector<std::vector<Point>> first_line;
size_t first_length = 0;

bool ready = false, held = false;
float last_ms = 0, drawn = 0, clock_ms = 0;  // clock_ms counts from the start of a step

std::vector<uint32_t> pixels;
std::vector<float> rice;  // how much flour lies on each pixel
Picture pictures[2][kLeans][kStages + 1];
int width = 0;
float unit = 0;

Plant& plant(int x, int y) { return plants[y + kSize][x + kSize]; }
bool in_sight(int x, int y) { return std::abs(x) + std::abs(y) <= kSize; }

float ease(float x) {
  x = std::clamp(x, 0.0f, 1.0f);
  return x * x * (3 - 2 * x);
}
float mix(float a, float b, float k) { return a + (b - a) * k; }

uint32_t hash(uint32_t x) {
  x = (x ^ x >> 15) * 0x2c1b3c6d;
  x = (x ^ x >> 12) * 0x297a2d39;
  return x ^ x >> 15;
}
float grain(uint32_t x) { return static_cast<float>(hash(x) & 1023) / 1023; }

// Adds a dot and its seven reflections.
void sow(Garden& g, int x, int y) {
  for (int sx : {x, -x})
    for (int sy : {y, -y}) g.push_back({sx, sy}), g.push_back({sy, sx});
}
void tidy(Garden& g) {
  std::sort(g.begin(), g.end());
  g.erase(std::unique(g.begin(), g.end()), g.end());
}

Garden next_seed() {
  Garden g;
  int bit = 0;
  for (int x = 0; x < 4; ++x)
    for (int y = 0; y <= x; ++y)
      if (kSeeds[seed] >> bit++ & 1) sow(g, x, y);
  seed = (seed + 1) % std::size(kSeeds);
  tidy(g);
  return g;
}

// Lets the page start moving towards garden `g`. Living flowers grow `older` steps older.
void become(Garden g, int older) {
  garden = std::move(g);
  for (const Point& p : diamond(kSize)) {
    Plant& q = plant(int(p.x), int(p.y));
    q.white_from = q.white, q.gold_from = q.gold;
    q.age = std::binary_search(garden.begin(), garden.end(), std::pair{int(p.x), int(p.y)}) ? std::max(1, q.age + older) : 0;
  }
  for (const Point& p : diamond(kSize))
    for (int d : {0, 1}) {
      const int x = int(p.x), y = int(p.y), nx = x + kX[d], ny = y + kY[d];
      if (!in_sight(nx, ny)) continue;
      before.set(x, y, d, kolam.bend(x, y, d));
      after.set(x, y, d, (plant(x, y).age > 0) != (plant(nx, ny).age > 0));
    }
  clock_ms = 0;
}

void advance() {
  Garden next = step(garden, rule);
  // A garden that has come to rest, or beats like a heart, gets a while to be looked at and is then sown again.
  if (std::find(past.begin(), past.end(), next) != past.end()) ++rest;
  past.push_back(next);
  if (past.size() > 6) past.erase(past.begin());
  if (rest > 6 || next.empty()) {
    rest = 0;
    past.clear();
    next = next_seed();
  }
  become(std::move(next), 1);
}

// Moves flowers and line to where they are `k` of the way through a step.
void pose(float k) {
  for (auto& row : plants)
    for (Plant& q : row) q.white = mix(q.white_from, q.white_to(), k), q.gold = mix(q.gold_from, q.gold_to(), k);
  for (const Point& p : diamond(kSize))
    for (int d : {0, 1}) {
      const int x = int(p.x), y = int(p.y);
      if (in_sight(x + kX[d], y + kY[d])) kolam.set(x, y, d, mix(before.bend(x, y, d), after.bend(x, y, d), k));
    }
}

Point place(Point p) { return {(p.x + kSize + 1) * unit, (p.y + kSize + 1) * unit}; }

struct Box {
  int x0, y0, x1, y1;  // inclusive
};

// Lays flour along a to b, in pixels, inside `box`.
void pour(Point a, Point b, float r, Box box) {
  const int x0 = std::max(box.x0, int(std::min(a.x, b.x) - r - 1)), x1 = std::min(box.x1, int(std::max(a.x, b.x) + r + 1));
  const int y0 = std::max(box.y0, int(std::min(a.y, b.y) - r - 1)), y1 = std::min(box.y1, int(std::max(a.y, b.y) + r + 1));
  const float dx = b.x - a.x, dy = b.y - a.y, len = dx * dx + dy * dy;
  for (int y = y0; y <= y1; ++y)
    for (int x = x0; x <= x1; ++x) {
      const float px = x + 0.5f - a.x, py = y + 0.5f - a.y;
      const float k = len > 0 ? std::clamp((px * dx + py * dy) / len, 0.0f, 1.0f) : 0;
      const float ex = px - k * dx, ey = py - k * dy, far = ex * ex + ey * ey;
      if (far >= (r + 0.5f) * (r + 0.5f)) continue;
      float& p = rice[y * width + x];
      p = std::max(p, std::min(1.0f, r + 0.5f - __builtin_sqrtf(far)));
    }
}

void set_down(Bloom kind, Point at, float open, uint32_t lean) {
  const int stage = static_cast<int>(open * kStages + 0.5f);
  if (stage <= 0) return;
  Picture& p = pictures[kind == Bloom::Marigold][lean][stage];
  if (!p.side) p = paint(kind, kRadius * unit, float(stage) / kStages, lean * 2.1f + 0.3f);
  const int left = int(at.x - p.side * 0.5f + 0.5f), top = int(at.y - p.side * 0.5f + 0.5f);
  for (int y = std::max(0, -top); y < p.side && top + y < width; ++y)
    for (int x = std::max(0, -left); x < p.side && left + x < width; ++x) {
      const uint32_t s = p.pixels[y * p.side + x], a = s >> 24;
      if (!a) continue;
      uint32_t& d = pixels[(top + y) * width + left + x];
      if (a == 255) {
        d = s;
        continue;
      }
      const uint32_t keep = (d >> 24) * (255 - a) / 255, all = a + keep;
      uint32_t out = all << 24;
      for (int c = 0; c < 24; c += 8) out |= ((s >> c & 255) * a + (d >> c & 255) * keep) / all << c;
      d = out;
    }
}

// Lays the line and the dot in the square round dot (x, y) again.
void relay(int x, int y, float thick) {
  const Point c = place({float(x), float(y)});
  const int half = int(unit * 0.5f + 1);
  const Box box{std::max(0, int(c.x) - half), std::max(0, int(c.y) - half), std::min(width - 1, int(c.x) + half),
                std::min(width - 1, int(c.y) + half)};
  for (int py = box.y0; py <= box.y1; ++py) std::fill_n(&rice[py * width + box.x0], box.x1 - box.x0 + 1, 0.0f);
  std::vector<Point> turn;
  for (int d = -1; d < 4; ++d) {  // its own four turns, and those of each neighbour that reach in
    const int nx = d < 0 ? x : x + kX[d], ny = d < 0 ? y : y + kY[d];
    if (!in_sight(nx, ny)) continue;
    for (int from = 0; from < 4; ++from) {
      turn.clear();
      kolam.quarter(nx, ny, from, (from + 1) & 3, turn);
      for (size_t i = 1; i < turn.size(); ++i) pour(place(turn[i - 1]), place(turn[i]), thick, box);
      const Point last = turn.back();
      turn.clear();
      kolam.quarter(nx, ny, (from + 1) & 3, from, turn);  // the same turn backwards starts at its end
      pour(place(last), place(turn[0]), thick, box);
    }
  }
  pour(c, c, std::max(0.8f, unit * 0.07f), box);
}

void draw() {
  const float thick = std::max(0.6f, unit * 0.042f);
  const std::vector<Point> dots = diamond(kSize);
  if (drawn < kDraw) {
    const Box all{0, 0, width - 1, width - 1};
    std::fill(rice.begin(), rice.end(), 0.0f);
    size_t left = static_cast<size_t>(drawn / kDraw * first_length);
    for (const auto& loop : first_line)
      for (size_t i = 1; i < loop.size() && left > 0; ++i, --left) pour(place(loop[i - 1]), place(loop[i]), thick, all);
    for (const Point& p : dots) pour(place(p), place(p), std::max(0.8f, unit * 0.07f), all);
    swept = true;
  } else {
    for (const Point& p : dots) {
      const int x = int(p.x), y = int(p.y);
      bool moved = swept;
      for (int d = 0; d < 4; ++d) moved |= kolam.bend(x, y, d) != poured.bend(x, y, d);
      if (moved) relay(x, y, thick);
    }
    for (const Point& p : dots)
      for (int d : {0, 1})
        if (in_sight(int(p.x) + kX[d], int(p.y) + kY[d])) poured.set(int(p.x), int(p.y), d, kolam.bend(int(p.x), int(p.y), d));
    swept = false;
  }
  for (size_t i = 0; i < pixels.size(); ++i)
    pixels[i] = rice[i] > 0 ? uint32_t(rice[i] * (205 + 45 * grain(i))) << 24 | 0xe2eefa : 0;

  for (const Point& p : dots) {
    const Plant& q = plant(int(p.x), int(p.y));
    const uint32_t lean = hash(int(p.x) * 31 + int(p.y) * 57 + 999) % kLeans;
    if (q.gold < 1) set_down(Bloom::Frangipani, place(p), q.white, lean);
    set_down(Bloom::Marigold, place(p), q.gold, lean);
  }
}

}  // namespace

extern "C" void __wasm_call_ctors();

// Reads the rule and sows the first seed. Returns 1 when smtc rejects the rule, and the page stays bare.
EXPORT(start) int start(int still) {
  __wasm_call_ctors();  // or else the linker runs every constructor again on each call from the page
  try {
    std::istringstream in{std::string(kRule)};
    rule = read_rule(in);
  } catch (const std::exception&) {
    return 1;
  }
  ready = true;
  become(next_seed(), 0);
  if (still) drawn = kDraw, clock_ms = kChange;
  pose(1);
  first_line = kolam.trace();
  for (const auto& loop : first_line) first_length += loop.size() - 1;
  if (!still) pose(0), clock_ms = 0;
  return 0;
}

// Sets the side of the square field in pixels.
EXPORT(resize) void resize(int w) {
  width = w;
  unit = static_cast<float>(w) / (kSide + 1);
  pixels.assign(static_cast<size_t>(w) * w, 0);
  rice.assign(pixels.size(), 0);
  swept = true;
  for (auto& kind : pictures)
    for (auto& lean : kind)
      for (Picture& p : lean) p = {};
}
EXPORT(pixels_ptr) const uint32_t* pixels_ptr() { return pixels.data(); }

// Plants at (x, y), both from 0 to 1, and at its reflections. A touch plants five, enough to live;
// a finger that stays down plants dot by dot and holds time still.
EXPORT(touch) void touch(float x, float y, int dragging) {
  const int cx = int(x * (kSide + 1) + 0.5f) - kSize - 1, cy = int(y * (kSide + 1) + 0.5f) - kSize - 1;
  if (!ready || !in_sight(cx, cy)) return;
  held = true;
  Garden g = garden;
  sow(g, cx, cy);
  if (!dragging)
    for (int d = 0; d < 4; ++d) sow(g, cx + kX[d], cy + kY[d]);
  tidy(g);
  if (g == garden) return;
  drawn = kDraw;
  rest = 0;
  past.clear();
  become(std::move(g), 0);
}
EXPORT(release) void release() { held = false; }

// Clears the floor and sows the next seed.
EXPORT(sow_again) void sow_again() {
  if (!ready) return;
  drawn = kDraw;
  rest = 0;
  past.clear();
  become(next_seed(), 0);
}

// Draws the field at `now` milliseconds. Returns how long until something moves again, or -1 for never.
EXPORT(frame) float frame(double now, int still) {
  const float dt = std::clamp(static_cast<float>(now) - last_ms, 0.0f, kStep);
  last_ms = static_cast<float>(now);
  if (!ready) return -1;
  if (still) {
    pose(1);
    draw();
    return -1;
  }
  const bool drawing = drawn < kDraw;
  drawn = std::min(kDraw, drawn + std::min(dt, 50.0f));
  // A step starts where the last one ended, so its first frame never jumps.
  clock_ms += clock_ms < kChange ? std::min(dt, 50.0f) : dt;
  if (!drawing && !held && clock_ms >= kStep) advance();
  pose(ease(clock_ms / kChange));
  draw();
  if (drawn < kDraw || clock_ms < kChange) return 0;
  return held ? -1 : std::max(0.0f, kStep - clock_ms);
}

namespace {
std::optional<Meadow> meadow;
std::optional<Soil> soil;
std::optional<Creatures> creatures;  // of that soil
const std::vector<Creatures::Sighting>* sightings = nullptr;
std::vector<Soil::Box> quiet;
}
EXPORT(meadow_start) const uint32_t* meadow_start(int w, int h, float unit, unsigned seed) {
  meadow.emplace(w, h, unit, seed);
  return meadow->pixels().data();
}
EXPORT(meadow_paint) void meadow_paint() {
  while (meadow->paint()) {}
  meadow->varnish();
}

// Say where the words are, then start. Painting takes seconds, so paintings/paint.mjs has done it. The same seed and words
// give the page the same soil; once adopted, only its roots are left to draw, on bare canvas.
EXPORT(soil_quiet) void soil_quiet(float x0, float y0, float x1, float y1) { quiet.push_back({x0, y0, x1, y1}); }
EXPORT(soil_start) uint32_t* soil_start(int w, int h, float unit, float surface, unsigned seed) {
  creatures.reset();
  soil.reset();  // before the next one, so there is never room for two
  soil.emplace(w, h, unit, surface, seed, std::move(quiet));
  quiet.clear();
  creatures.emplace(*soil, w, h, unit, seed);
  return soil->canvas();
}
EXPORT(soil_paint) void soil_paint() {
  while (soil->paint()) {}
  soil->varnish();
}
EXPORT(soil_adopt) void soil_adopt() { soil->adopt(); }
EXPORT(soil_grow) int soil_grow(float front) { return soil->grow(front); }
EXPORT(soil_top) float soil_top() { return soil->top(); }
EXPORT(soil_bottom) float soil_bottom() { return soil->bottom(); }
EXPORT(pose_count) int pose_count() { return creatures->poses(); }
EXPORT(pose_paint) const uint32_t* pose_paint(int pose) { return creatures->paint(pose).data(); }
EXPORT(pose_width) int pose_width() { return creatures->wide; }
EXPORT(pose_height) int pose_height() { return creatures->tall; }
EXPORT(creatures_at) int creatures_at(float seconds, float top, float bottom, float window_top, float window_bottom) {
  return int((sightings = &creatures->at(seconds, top, bottom, window_top, window_bottom))->size());
}
EXPORT(creatures_ptr) const void* creatures_ptr() { return sightings->data(); }
