#pragma once

#include <array>

namespace Core {

// Key codes match Win32 virtual keys, so games never need <windows.h>.
namespace Key {
constexpr int MouseLeft = 0x01, MouseRight = 0x02, Tab = 0x09, Enter = 0x0D, Shift = 0x10;
constexpr int Escape = 0x1B, Space = 0x20, Up = 0x26, Down = 0x28;
constexpr int F1 = 0x70, F3 = 0x72, F10 = 0x79, LeftBracket = 0xDB, RightBracket = 0xDD;
}  // namespace Key

class InputState {
public:
  void SetKey(int key, bool down) {
    if (!Valid(key)) return;
    if (down && !down_[key]) pressed_[key] = true;
    down_[key] = down;
  }
  void AddMouse(float dx, float dy) { mouseX_ += dx; mouseY_ += dy; }

  [[nodiscard]] bool IsDown(int key) const { return Valid(key) && down_[key]; }
  // True for exactly one update step after the key goes down.
  [[nodiscard]] bool WasPressed(int key) const { return Valid(key) && pressed_[key]; }
  [[nodiscard]] float MouseDeltaX() const { return mouseX_; }
  [[nodiscard]] float MouseDeltaY() const { return mouseY_; }

  void EndStep() { pressed_.fill(false); mouseX_ = 0.0f; mouseY_ = 0.0f; }

private:
  static bool Valid(int key) { return key >= 0 && key < 256; }
  std::array<bool, 256> down_{};
  std::array<bool, 256> pressed_{};
  float mouseX_ = 0.0f;
  float mouseY_ = 0.0f;
};

}  // namespace Core
