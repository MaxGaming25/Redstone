#include "Physics/PhysicsWorld.h"

#include <sstream>

namespace Physics {

void PhysicsWorld::Initialize() {
  simTime_ = 0.0f;
}

void PhysicsWorld::Step(float dt) {
  simTime_ += dt;
}

std::string PhysicsWorld::Status() const {
  std::ostringstream ss;
  ss << "Physics[t=" << simTime_ << "]";
  return ss.str();
}

} // namespace Physics
