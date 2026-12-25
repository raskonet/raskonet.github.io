#pragma once
#include <vector>

struct Point {
  float x, y;
};

// A diamond of dots, 1-3-...-(2n+1)-...-3-1, read row by row.
std::vector<Point> diamond(int n);

// Directions: right, down, left, up.
constexpr int kX[] = {1, 0, -1, 0}, kY[] = {0, 1, 0, -1};

// The line around a diamond of dots. Between two neighbours it crosses (bend 0) or turns back (bend 1),
// and any bend in between is a line on its way from one to the other.
struct Kolam {
  explicit Kolam(int n) : n(n), bends((2 * n + 1) * (2 * n + 1) * 2) {}
  float bend(int x, int y, int d) const;
  void set(int x, int y, int d, float bend);  // d is right or down, towards a dot inside the diamond

  // Appends the quarter turn round dot (x, y) between two adjacent directions, without its last point.
  void quarter(int x, int y, int from, int to, std::vector<Point>& out) const;
  // The whole line as closed loops, in the order a hand would draw it. Bends are read as 0 or 1.
  std::vector<std::vector<Point>> trace() const;

  static constexpr int kSteps = 8;  // points per quarter turn
  const int n;

 private:
  std::vector<float> bends;
};
