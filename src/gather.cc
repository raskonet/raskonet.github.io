#include "gather.h"

// sig lists the words first, then every cell under its own name, whether or not lower() kept it.
// So a cell lives in the first entry that holds it and is declared.
int gather(const smtc::Formula& f, int id) {
  for (size_t i = 0; i < f.sig.size(); ++i)
    for (int bit : f.sig[i].second)
      if (bit == id && f.smt.find("(declare-const " + smtc::symbol(f.sig[i].first, 0) + " ") != std::string::npos)
        return static_cast<int>(i);
  return kDissolved;
}
