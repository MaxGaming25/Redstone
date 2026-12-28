#pragma once

#include <any>
#include <cstdint>
#include <typeindex>
#include <unordered_map>
#include <unordered_set>

namespace Engine {

using EntityId = std::uint32_t;

struct Transform {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
};

// Simple component store. Pointers from Get stay valid until that component is removed.
class ECS {
public:
  EntityId CreateEntity();
  void DestroyEntity(EntityId id);
  [[nodiscard]] bool IsAlive(EntityId id) const { return alive_.contains(id); }
  [[nodiscard]] std::size_t EntityCount() const { return alive_.size(); }

  template <class T>
  bool Set(EntityId id, const T& value) {
    if (!IsAlive(id)) return false;
    components_[typeid(T)][id] = value;
    return true;
  }
  template <class T>
  [[nodiscard]] T* Get(EntityId id) {
    const auto pool = components_.find(typeid(T));
    if (pool == components_.end()) return nullptr;
    const auto it = pool->second.find(id);
    return it == pool->second.end() ? nullptr : std::any_cast<T>(&it->second);
  }
  template <class T>
  void Remove(EntityId id) {
    const auto pool = components_.find(typeid(T));
    if (pool != components_.end()) pool->second.erase(id);
  }

  void SetTransform(EntityId id, const Transform& t) { Set(id, t); }
  [[nodiscard]] bool TryGetTransform(EntityId id, Transform& out) const;

private:
  EntityId nextId_ = 1;
  std::unordered_set<EntityId> alive_;
  std::unordered_map<std::type_index, std::unordered_map<EntityId, std::any>> components_;
};

}  // namespace Engine
