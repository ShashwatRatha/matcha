#include "errors.hpp"

#include <iostream>

extern bool log;

template <typename... Args>
void emitError(Args&&... args) {
  if (!log) return;

  (std::cerr << ... << args) << "\n";
}
