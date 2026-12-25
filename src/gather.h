#pragma once
#include "smtc.h"

// Where cell `id` of the circuit went when smtc compiled it: the index in f.sig of the
// symbol that now carries it, or kDissolved when the compiler no longer needs it.
constexpr int kDissolved = -1;
int gather(const smtc::Formula& f, int id);
