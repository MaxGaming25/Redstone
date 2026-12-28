#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <cstdint>
#include <string>
#include <vector>

namespace Platform {

struct WindowDesc {
  int width = 1280;
  int height = 720;
  const char* title = "Max's Redstone";
};

class Window {
public:
  ~Window();

  bool Create(const WindowDesc& desc);
  void Destroy();
  bool PumpEvents();

  bool IsKeyDown(int virtualKey) const;
  void GetMouseDelta(float& outDeltaX, float& outDeltaY);

  bool GetClientSize(int& outWidth, int& outHeight) const;
  [[nodiscard]] bool HasFocus() const;
  // The native HWND.
  [[nodiscard]] void* Handle() const;
  void SetTitle(const char* title) const;
  void SetCursorLock(bool lock);
  // Borderless window covering the current monitor.
  void ToggleFullscreen();

private:
#ifdef _WIN32
  static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

  HWND m_hwnd = nullptr;
  bool m_running = false;
  bool m_keyDown[256]{};
  bool m_hasMousePosition = false;
  POINT m_lastMousePosition{};
  float m_mouseDeltaX = 0.0f;
  float m_mouseDeltaY = 0.0f;
  bool m_cursorLocked = false;
  bool m_fullscreen = false;
  WINDOWPLACEMENT m_placement{sizeof(WINDOWPLACEMENT)};
#endif
};

} // namespace Platform
