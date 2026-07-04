#pragma once

#include <iostream>

extern bool logShit;

template <typename... Args>
void emitError(Args&&... args) {
  if (!logShit) return;

  (std::cerr << ... << args) << "\n";
}
