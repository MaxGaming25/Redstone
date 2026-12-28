#include "Tools/DebugOverlay.h"

namespace Tools {

void DebugOverlay::Initialize() {
  blink_ = 0.0f;
}

void DebugOverlay::Tick(float dt) {
  blink_ += dt;
  if (blink_ > 1.0f) {
    blink_ = 0.0f;
  }
}

} // namespace Tools
