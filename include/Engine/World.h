#pragma once

#include "Engine/ECS.h"
#include "Engine/Scene.h"

#include <string>

namespace Engine {

class World {
public:
  void Initialize();
  void Tick(float dt);
  [[nodiscard]] std::string Status() const;

  ECS& GetECS() { return ecs_; }
  const ECS& GetECS() const { return ecs_; }

private:
  ECS ecs_;
  Scene scene_;
  float uptime_ = 0.0f;
};

} // namespace Engine
