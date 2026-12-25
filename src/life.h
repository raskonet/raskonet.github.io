#pragma once
#include <array>
#include <iosfwd>
#include <utility>
#include <vector>

// The live dots, sorted, on a floor with no edges.
using Garden = std::vector<std::pair<int, int>>;

// Whether a dot lives next, for each of the 512 ways the 3x3 block around it can be. Bit 4 is the dot itself.
using Rule = std::array<bool, 512>;

// Reads the rule out of a gate netlist with inputs near[0..8] and one output, using smtc.
// Throws std::runtime_error unless smtc's formula agrees with the gates on all 512.
Rule read_rule(std::istream& blif);

Garden step(const Garden& now, const Rule& rule);
