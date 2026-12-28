#pragma once

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include <cstdint>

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
  void PresentBgra(const std::uint32_t* pixels, int width, int height) const;
  void SetTitle(const char* title) const;
  void SetCursorLock(bool lock);
  void DrawOverlayText(const char* text, int x, int y, std::uint32_t rgb) const;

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
#endif
};

} // namespace Platform
