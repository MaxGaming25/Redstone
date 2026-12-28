#pragma once

#include "Core/Input.h"
#include "Renderer/Renderer.h"

#include <string>

namespace Core {

// Every game built on Redstone implements this interface.
class IGame {
public:
  virtual ~IGame() = default;
  virtual void Initialize() {}
  virtual void Shutdown() {}
  virtual void Update(float dt, const InputState& input) = 0;
  virtual void Render(Renderer::Renderer& renderer) = 0;
  [[nodiscard]] virtual std::string Title() const { return "Redstone"; }
  [[nodiscard]] virtual bool WantsCursorLock() const { return false; }
  [[nodiscard]] virtual bool ShouldQuit() const { return false; }
};

}  // namespace Core
