#pragma once

#include <string>

namespace Assets {

class AssetPipeline {
public:
  void Initialize();
  void Tick(float dt);
  [[nodiscard]] std::string Status() const;

private:
  int assetsLoaded_ = 0;
  float streamBudgetMb_ = 2048.0f;
  float time_ = 0.0f;
};

} // namespace Assets
