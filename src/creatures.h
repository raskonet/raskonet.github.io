// Whoever lives in the ground and the water: a few painted poses of each, and where each one is at a given time.
#pragma once
#include "soil.h"

class Creatures {
 public:
  // One picture, w by h, to be put at (a, b, c, d, e, f) as a canvas transform, from its middle.
  struct Sighting {
    float pose, a, b, c, d, e, f, alpha;
  };
  Creatures(const Soil& soil, int width, int height, float unit, uint32_t seed);

  int poses() const { return int(poses_.size()); }
  const std::vector<uint32_t>& paint(int pose);  // ABGR; its size is then in wide and tall
  int wide = 0, tall = 0;
  // Those between two heights, when the window is between two others.
  const std::vector<Sighting>& at(float seconds, float top, float bottom, float window_top, float window_bottom);

 private:
  enum Kind { Mole, Rabbit, Ant, Worm, Koi, Fry, Bubble, Jelly, Tail };
  struct Pose {
    Kind kind;
    int coat;
    float turn;  // how far through its movement, from 0 to 1
  };
  struct Beast {
    Kind kind;
    int look;  // its first pose
    float x, y, size, phase, speed, reach, rise;
    const Soil::Home* home = nullptr;
    size_t from = 0, to = 0;  // the part of the path it uses
  };
  void tease(float seconds, float window_top, float window_bottom);
  int look(Kind kind, int coat) const;
  void put(const Beast& b, int pose, float x, float y, float c, float d, float flip, float scale, float alpha);

  const Soil& soil_;
  float unit_, width_, height_;
  std::vector<Pose> poses_;
  std::vector<Beast> beasts_;
  std::vector<uint32_t> pixels_;
  std::vector<Sighting> seen_;
  float due_ = -1, deep_ = 0;  // when it passes next, and how far down
};
