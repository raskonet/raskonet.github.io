#include "life.h"

#include <algorithm>
#include <stdexcept>

#include "smtc.h"

Rule read_rule(std::istream& blif) {
  std::vector<std::pair<std::string, int>> outs;
  const smtc::Netlist g = smtc::read_blif(blif, &outs);
  const std::vector<int> inputs = g.inputs();
  if (outs.size() != 1 || inputs.size() != 9) throw std::runtime_error("The rule needs 9 inputs and 1 output.");
  const std::string mismatch = smtc::verify(g, smtc::lower(g, 1, {outs[0].second}), 512);
  if (!mismatch.empty()) throw std::runtime_error(mismatch);

  Rule rule;
  for (int block = 0; block < 512; block += 64) {  // smtc simulates 64 at a time
    std::vector<uint64_t> drive;
    for (int id : inputs) {
      const int bit = g.name[id].at(5) - '0';  // near[k]
      uint64_t lanes = 0;
      for (int j = 0; j < 64; ++j) lanes |= static_cast<uint64_t>((block + j) >> bit & 1) << j;
      drive.push_back(lanes);
    }
    const uint64_t next = smtc::simulate(g, {drive})[0][outs[0].second];
    for (int j = 0; j < 64; ++j) rule[block + j] = next >> j & 1;
  }
  return rule;
}

Garden step(const Garden& now, const Rule& rule) {
  Garden near;
  for (const auto& [x, y] : now)
    for (int dy = -1; dy <= 1; ++dy)
      for (int dx = -1; dx <= 1; ++dx) near.push_back({x + dx, y + dy});
  std::sort(near.begin(), near.end());
  near.erase(std::unique(near.begin(), near.end()), near.end());

  Garden next;
  for (const auto& [x, y] : near) {
    int block = 0;
    for (int k = 0; k < 9; ++k)
      block |= std::binary_search(now.begin(), now.end(), std::pair{x + k % 3 - 1, y + k / 3 - 1}) << k;
    if (rule[block]) next.push_back({x, y});
  }
  return next;
}
