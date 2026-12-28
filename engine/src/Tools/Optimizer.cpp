#include "Tools/Optimizer.h"

#include <sstream>

namespace Tools {

void Optimizer::Initialize() {
  cpuBudgetMs_ = 16.6f;
  gpuBudgetMs_ = 16.6f;
}

void Optimizer::Tick(float) {
  // Future adaptive quality hooks.
}

std::string Optimizer::Status() const {
  std::ostringstream ss;
  ss << "Optimizer[cpu=" << cpuBudgetMs_ << "ms gpu=" << gpuBudgetMs_ << "ms]";
  return ss.str();
}

} // namespace Tools
