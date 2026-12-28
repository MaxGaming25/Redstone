#pragma once

#include <string>
#include <vector>

namespace Engine {

class Scene {
public:
  void SetName(const std::string& name);
  void AddLayer(const std::string& layerName);
  [[nodiscard]] std::string Summary() const;

private:
  std::string name_ = "DefaultScene";
  std::vector<std::string> layers_;
};

} // namespace Engine
