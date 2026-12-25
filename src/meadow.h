// A garden at dusk, painted one plant at a time with a bristle brush.
#pragma once
#include "easel.h"

class Meadow final : Easel {
 public:
  Meadow(int width, int height, float unit, uint32_t seed);
  bool paint();    // the next plant, back to front; false once there are none left
  void varnish();  // all of it again, in oils
  using Easel::pixels;

 private:
  enum Kind { Blade, Leaf, Cosmos, Poppy, Marigold, Daisy, Spire, Lace };
  struct Plant {
    Kind kind;
    float x, y, depth;  // where its head is; depth 0 is far, 1 is near
  };
  struct Bloom {
    Vec at, across, up, out;  // the plane of the flower, and the way it faces
    float radius;
  };
  struct Petal {
    float angle, length, width, lift, curl, belly;  // belly: how near the tip it is widest
    Colour base, tip;
  };

  Colour ground(float x, float y) const;
  Colour seen(Colour c, float x, float y) const override;
  void stem(Vec from, Vec bend, Vec to, float width, Colour base, Colour tip);
  void leaf(Vec from, float angle, float length, float width);
  Bloom bloom(float x, float y, float radius);
  void petals(const Bloom& b, std::vector<Petal> all);
  void heart(const Bloom& b, float radius, Colour dark, Colour light);
  void flower(const Plant& p);

  float depth_ = 1;
  std::vector<uint32_t> dusk_;  // what is behind all of it
  std::vector<Plant> plants_;
  size_t next_ = 0;
};
