// Checks gather() on smtc's serializer example.
#include "gather.h"

#include <fstream>
#include <iostream>

int main(int, char** argv) {
  std::ifstream in(std::string(argv[1]) + "/serializer.blif");
  std::vector<std::pair<std::string, int>> outs;
  smtc::Netlist g = smtc::read_blif(in, &outs);
  smtc::find_reset(g);
  std::vector<int> watch;
  for (const auto& o : outs) watch.push_back(o.second);
  g = smtc::cone(g, watch);
  const smtc::Formula f = smtc::lower(g, 16, watch);

  int wrong = 0;
  for (int i = 0; i < g.size(); ++i) {
    const std::string& n = g.name[i];
    std::string want = "dissolved";
    if (n.rfind("data[", 0) == 0) want = "data";
    else if (n == "rst" || n == "load" || n == "shift[7]") want = n;
    else if (n.rfind("shift[", 0) == 0) want = "shift[6:0]";
    const int at = gather(f, i);
    const std::string got = at == kDissolved                             ? "dissolved"
                            : at >= 0 && at < static_cast<int>(f.sig.size()) ? f.sig[at].first
                                                                         : "out of range";
    if (got == want) continue;
    if (++wrong <= 8) std::cout << (n.empty() ? "cell " + std::to_string(i) : n) << ": want " << want << ", got " << got << "\n";
  }
  if (wrong) std::cout << wrong << " of " << g.size() << " cells are in the wrong place\n";
  else std::cout << "ok\n";
  return wrong != 0;
}
