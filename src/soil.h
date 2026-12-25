// What is under the garden: earth and roots, and far down water, lit from the middle of the world.
#pragma once
#include "easel.h"

class Soil final : Easel {
 public:
  struct Box {
    float x0, y0, x1, y1;
  };
  struct Point {
    float x, y;
  };
  struct Home {
    enum Kind { Mole, Rabbit, Ants } kind;
    float size;
    size_t middle;            // where on the path its room is
    std::vector<Point> path;  // the way through it
  };
  // `surface` is where the garden stands; above it the canvas is bare. In a quiet box there are words.
  Soil(int width, int height, float unit, float surface, uint32_t seed, std::vector<Box> quiet);
  int paint();             // the next strip or thing; how many rows have been reached, or 0 once it is finished
  void varnish();          // all of it again, in oils
  void adopt() { row_ = height_, next_ = things_.size(); }  // the ground was painted elsewhere, from the same seed
  bool grow(float front);  // a few more pieces of root, no deeper than this; false once there are none
  float top() const { return top_; }  // the rows the last call to grow() touched
  float bottom() const { return bottom_; }
  using Easel::pixels;
  uint32_t* canvas() { return pixels_.data(); }

  const std::vector<Home>& homes() const { return homes_; }
  float shore(float x) const { return shore_[size_t(std::clamp(int(x), 0, width_ - 1))]; }
  float hollow(float x, float y) const;  // from 0, solid, to 1, open
  float away(float x, float y) const;    // how far the nearest quiet box is

 private:
  enum Kind { Stone, Shell, Egg, Blade, Boat };
  struct Thing {
    Kind kind;
    float x, y, size, angle, bottom;  // bottom: the ground has to be painted this far first
    Colour colour;
  };
  struct Twig {  // a piece of root
    float x0, y0, x1, y1, angle0, angle1, width0, width1, when, along, show;
    int grain;
    Colour colour;
  };

  float surface(float x) const { return surface_[size_t(std::clamp(int(x), 0, width_ - 1))]; }
  Colour ground(float x, float y) const;
  void dig(float x, float y, float radius);
  std::vector<Point> tunnel(float x, float y, float angle, float radius, float length);
  void burrow(Home::Kind kind, float from, float to);
  void nest();
  void wreck();
  void root(float x, float y, float angle, float width, float length, float late, float faint);
  void strip();
  void stone(const Thing& p);
  void shell(const Thing& p);
  void boat(const Thing& p);
  void twig(const Twig& p);

  std::vector<Box> quiet_;
  std::vector<float> surface_, shore_;  // where the earth starts and ends, for each column
  int cells_, rows_;
  std::vector<uint8_t> hollow_;  // for each CSS pixel
  std::vector<Home> homes_;
  float boat_ = 0;  // half its length, or 0 if there is none
  Point stuck_{}, lamp_{};
  std::vector<Thing> things_;
  std::vector<Twig> twigs_;
  size_t next_ = 0, grown_ = 0;
  int row_ = 0;
  float top_ = 0, bottom_ = 0;
};
