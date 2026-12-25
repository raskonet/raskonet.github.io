// Checks that the gates are Conway's rule, and that the floor can carry a signal: Gosper's gun
// fires a glider every 30 steps, the wire from which Life's Turing machines are built.
#undef NDEBUG
#include "life.h"

#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <string>

int main() {
  std::ifstream blif("circuit/life.blif");
  const Rule rule = read_rule(blif);
  for (int block = 0; block < 512; ++block) {
    const int count = __builtin_popcount(block & ~16);
    assert(rule[block] == (count == 3 || (count == 2 && block & 16)));
  }

  const std::string gun[] = {"........................O...........", "......................O.O...........",
                             "............OO......OO............OO", "...........O...O....OO............OO",
                             "OO........O.....O...OO..............", "OO........O...O.OO....O.O...........",
                             "..........O.....O.......O...........", "...........O...O....................",
                             "............OO......................"};
  Garden g;
  for (int y = 0; y < 9; ++y)
    for (int x = 0; x < 36; ++x)
      if (gun[y][x] == 'O') g.push_back({x, y});
  std::sort(g.begin(), g.end());
  assert(g.size() == 36);
  for (int shot = 1; shot <= 10; ++shot) {
    for (int i = 0; i < 30; ++i) g = step(g, rule);
    assert(g.size() == 36u + 5 * shot);
  }
  std::cout << "life ok\n";
}
