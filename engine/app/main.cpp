#include "engine_core/version.hpp"

#include <iostream>

int main() {
  std::cout << "agota engine " << agota::version_string() << "\n";
  return 0;
}
