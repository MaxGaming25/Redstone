#include "Engine/ECS.h"

#include <algorithm>

namespace Engine {

EntityId ECS::CreateEntity() {
  const EntityId id = nextId_++;
  alive_.push_back(id);
  transforms_[id] = Transform{};
  return id;
}

void ECS::DestroyEntity(EntityId id) {
  alive_.erase(std::remove(alive_.begin(), alive_.end(), id), alive_.end());
  transforms_.erase(id);
}

void ECS::SetTransform(EntityId id, const Transform& t) {
  transforms_[id] = t;
}

bool ECS::TryGetTransform(EntityId id, Transform& out) const {
  const auto it = transforms_.find(id);
  if (it == transforms_.end()) {
    return false;
  }
  out = it->second;
  return true;
}

std::size_t ECS::EntityCount() const {
  return alive_.size();
}

} // namespace Engine
