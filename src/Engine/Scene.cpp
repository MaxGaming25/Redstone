#include "Engine/Scene.h"

#include <sstream>

namespace Engine {

void Scene::SetName(const std::string& name) {
  name_ = name;
}

void Scene::AddLayer(const std::string& layerName) {
  layers_.push_back(layerName);
}

std::string Scene::Summary() const {
  std::ostringstream ss;
  ss << "Scene[name=" << name_ << " layers=" << layers_.size() << "]";
  return ss.str();
}

} // namespace Engine
