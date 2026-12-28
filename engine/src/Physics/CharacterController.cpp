#include "Physics/CharacterController.h"

#include <algorithm>
#include <sstream>

namespace Physics {

void CharacterController::Initialize() {
  velocity_ = 0.0f;
  stamina_ = 100.0f;
}

void CharacterController::Tick(float dt) {
  velocity_ = std::min(6.0f, velocity_ + dt * 0.4f);
  stamina_ = std::max(30.0f, stamina_ - dt * 0.05f);
}

std::string CharacterController::Status() const {
  std::ostringstream ss;
  ss << "Character[v=" << velocity_ << " st=" << stamina_ << "]";
  return ss.str();
}

} // namespace Physics
