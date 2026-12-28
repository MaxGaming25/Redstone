#pragma once

#include <string>

namespace Physics {

class PhysicsWorld {
public:
  void Initialize();
  void Step(float dt);
  [[nodiscard]] std::string Status() const;

private:
  float simTime_ = 0.0f;
};

} // namespace Physics
