#include "Engine/ECS.h"

namespace Engine {

EntityId ECS::CreateEntity() {
  const EntityId id = nextId_++;
  alive_.insert(id);
  Set(id, Transform{});
  return id;
}

void ECS::DestroyEntity(EntityId id) {
  if (alive_.erase(id) == 0) return;
  for (auto& [type, pool] : components_) pool.erase(id);
}

bool ECS::TryGetTransform(EntityId id, Transform& out) const {
  const auto pool = components_.find(typeid(Transform));
  if (pool == components_.end()) return false;
  const auto it = pool->second.find(id);
  if (it == pool->second.end()) return false;
  out = std::any_cast<const Transform&>(it->second);
  return true;
}

}  // namespace Engine
