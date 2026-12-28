#include "Assets/AssetPipeline.h"

#include <sstream>

namespace Assets {

void AssetPipeline::Initialize() {
  assetsLoaded_ = 32;
  time_ = 0.0f;
}

void AssetPipeline::Tick(float dt) {
  time_ += dt;
}

std::string AssetPipeline::Status() const {
  std::ostringstream ss;
  ss << "Assets[loaded=" << assetsLoaded_ << " budgetMB=" << streamBudgetMb_ << " t=" << time_ << "]";
  return ss.str();
}

} // namespace Assets
