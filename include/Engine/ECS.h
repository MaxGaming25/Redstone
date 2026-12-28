#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace Engine {

using EntityId = std::uint32_t;

struct Transform {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
};

class ECS {
public:
  EntityId CreateEntity();
  void DestroyEntity(EntityId id);
  void SetTransform(EntityId id, const Transform& t);
  [[nodiscard]] bool TryGetTransform(EntityId id, Transform& out) const;
  [[nodiscard]] std::size_t EntityCount() const;

private:
  EntityId nextId_ = 1;
  std::vector<EntityId> alive_;
  std::unordered_map<EntityId, Transform> transforms_;
};

} // namespace Engine
