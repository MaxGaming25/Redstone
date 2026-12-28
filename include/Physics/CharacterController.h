#pragma once

#include <string>

namespace Physics {

class CharacterController {
public:
  void Initialize();
  void Tick(float dt);
  [[nodiscard]] std::string Status() const;

private:
  float velocity_ = 0.0f;
  float stamina_ = 100.0f;
};

} // namespace Physics
