#pragma once

#include <string>

namespace Tools {

class Optimizer {
public:
  void Initialize();
  void Tick(float dt);
  [[nodiscard]] std::string Status() const;

private:
  float cpuBudgetMs_ = 16.6f;
  float gpuBudgetMs_ = 16.6f;
};

} // namespace Tools
