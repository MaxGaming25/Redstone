#pragma once

namespace Tools {

class DebugOverlay {
public:
  void Initialize();
  void Tick(float dt);

private:
  float blink_ = 0.0f;
};

} // namespace Tools
