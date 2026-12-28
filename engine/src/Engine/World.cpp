#include "Engine/World.h"

#include <sstream>

namespace Engine {

void World::Initialize() {
  scene_.SetName("FPSPrototypeScene");
  scene_.AddLayer("Gameplay");
  scene_.AddLayer("FX");
  scene_.AddLayer("UI");

  for (int i = 0; i < 8; ++i) {
    const auto e = ecs_.CreateEntity();
    Transform t;
    t.x = static_cast<float>(i) * 1.5f;
    ecs_.SetTransform(e, t);
  }
}

void World::Tick(float dt) {
  uptime_ += dt;
}

std::string World::Status() const {
  std::ostringstream ss;
  ss << "World[entities=" << ecs_.EntityCount() << " uptime=" << uptime_ << "]";
  return ss.str();
}

} // namespace Engine
