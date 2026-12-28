#include "Platform/Window.h"

#include <cstring>

#ifdef _WIN32
#include <windowsx.h>
#endif

namespace Platform {

Window::~Window() {
  Destroy();
}

bool Window::Create(const WindowDesc& desc) {
#ifdef _WIN32
  WNDCLASSEXA windowClass{};
  windowClass.cbSize = sizeof(windowClass);
  windowClass.style = CS_HREDRAW | CS_VREDRAW;
  windowClass.lpfnWndProc = &Window::WindowProc;
  windowClass.hInstance = GetModuleHandleA(nullptr);
  windowClass.lpszClassName = "MaxsRedstoneWindowClass";

  const ATOM classAtom = RegisterClassExA(&windowClass);
  if (classAtom == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
    return false;
  }

  const DWORD style = WS_OVERLAPPEDWINDOW;
  RECT windowRect{0, 0, desc.width, desc.height};
  AdjustWindowRect(&windowRect, style, FALSE);

  m_hwnd = CreateWindowExA(
      0,
      windowClass.lpszClassName,
      desc.title,
      style,
      CW_USEDEFAULT,
      CW_USEDEFAULT,
      windowRect.right - windowRect.left,
      windowRect.bottom - windowRect.top,
      nullptr,
      nullptr,
      windowClass.hInstance,
      this);

  if (m_hwnd == nullptr) {
    return false;
  }

  ShowWindow(m_hwnd, SW_SHOW);
  UpdateWindow(m_hwnd);

  m_running = true;
  m_cursorLocked = false;
  std::memset(m_keyDown, 0, sizeof(m_keyDown));
  return true;
#else
  (void)desc;
  return false;
#endif
}

void Window::Destroy() {
#ifdef _WIN32
  SetCursorLock(false);
  if (m_hwnd != nullptr) {
    DestroyWindow(m_hwnd);
    m_hwnd = nullptr;
  }
  m_running = false;
#endif
}

bool Window::PumpEvents() {
#ifdef _WIN32
  MSG message{};
  while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE)) {
    TranslateMessage(&message);
    DispatchMessageA(&message);
  }

  if (m_cursorLocked && HasFocus()) {
    RECT rc{};
    GetClientRect(m_hwnd, &rc);
    POINT tl{rc.left, rc.top};
    POINT br{rc.right, rc.bottom};
    ClientToScreen(m_hwnd, &tl);
    ClientToScreen(m_hwnd, &br);
    RECT clip{tl.x, tl.y, br.x, br.y};
    ClipCursor(&clip);

    POINT center{(tl.x + br.x) / 2, (tl.y + br.y) / 2};
    SetCursorPos(center.x, center.y);
    m_lastMousePosition = center;
  }

  return m_running;
#else
  return false;
#endif
}

bool Window::IsKeyDown(int virtualKey) const {
#ifdef _WIN32
  if (virtualKey < 0 || virtualKey > 255 || !HasFocus()) {
    return false;
  }
  // Keyboard state comes from window messages. Only mouse buttons are polled,
  // because their release is not reported when it happens outside the window.
  if (virtualKey == VK_LBUTTON || virtualKey == VK_RBUTTON) {
    return (GetAsyncKeyState(virtualKey) & 0x8000) != 0;
  }
  return m_keyDown[virtualKey];
#else
  (void)virtualKey;
  return false;
#endif
}

bool Window::HasFocus() const {
#ifdef _WIN32
  return m_hwnd != nullptr && GetForegroundWindow() == m_hwnd;
#else
  return false;
#endif
}

void* Window::Handle() const {
#ifdef _WIN32
  return m_hwnd;
#else
  return nullptr;
#endif
}

void Window::GetMouseDelta(float& outDeltaX, float& outDeltaY) {
#ifdef _WIN32
  outDeltaX = HasFocus() ? m_mouseDeltaX : 0.0f;
  outDeltaY = HasFocus() ? m_mouseDeltaY : 0.0f;
  m_mouseDeltaX = 0.0f;
  m_mouseDeltaY = 0.0f;
#else
  outDeltaX = 0.0f;
  outDeltaY = 0.0f;
#endif
}

bool Window::GetClientSize(int& outWidth, int& outHeight) const {
#ifdef _WIN32
  if (!m_hwnd) {
    outWidth = 0;
    outHeight = 0;
    return false;
  }
  RECT r{};
  if (!GetClientRect(m_hwnd, &r)) {
    outWidth = 0;
    outHeight = 0;
    return false;
  }
  outWidth = r.right - r.left;
  outHeight = r.bottom - r.top;
  return true;
#else
  outWidth = 0;
  outHeight = 0;
  return false;
#endif
}

void Window::SetTitle(const char* title) const {
#ifdef _WIN32
  if (m_hwnd && title) {
    SetWindowTextA(m_hwnd, title);
  }
#else
  (void)title;
#endif
}

void Window::SetCursorLock(bool lock) {
#ifdef _WIN32
  if (lock == m_cursorLocked) return;  // Called every frame, so only act on changes.
  m_cursorLocked = lock;
  if (lock) {
    while (ShowCursor(FALSE) >= 0) {
    }
  } else {
    ClipCursor(nullptr);
    while (ShowCursor(TRUE) < 0) {
    }
  }
#else
  (void)lock;
#endif
}

void Window::ToggleFullscreen() {
#ifdef _WIN32
  if (!m_hwnd) return;
  if (!m_fullscreen) {
    MONITORINFO monitor{sizeof(MONITORINFO)};
    if (!GetWindowPlacement(m_hwnd, &m_placement) ||
        !GetMonitorInfoA(MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST), &monitor)) {
      return;
    }
    const RECT& area = monitor.rcMonitor;
    SetWindowLongPtrA(m_hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
    SetWindowPos(m_hwnd, HWND_TOP, area.left, area.top, area.right - area.left, area.bottom - area.top,
                 SWP_FRAMECHANGED);
  } else {
    SetWindowLongPtrA(m_hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
    SetWindowPlacement(m_hwnd, &m_placement);
    SetWindowPos(m_hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
  }
  m_fullscreen = !m_fullscreen;
#endif
}

LRESULT CALLBACK Window::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
#ifdef _WIN32
  Window* self = nullptr;

  if (message == WM_NCCREATE) {
    const auto* createStruct = reinterpret_cast<const CREATESTRUCTA*>(lParam);
    self = static_cast<Window*>(createStruct->lpCreateParams);
    SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
  } else {
    self = reinterpret_cast<Window*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
  }

  if (self != nullptr) {
    return self->HandleMessage(hwnd, message, wParam, lParam);
  }
#endif

  return DefWindowProcA(hwnd, message, wParam, lParam);
}

LRESULT Window::HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
  switch (message) {
    case WM_ACTIVATEAPP:
      if (wParam == FALSE) {
        std::memset(m_keyDown, 0, sizeof(m_keyDown));
      }
      return 0;

    case WM_CLOSE:
      m_running = false;
      return 0;

    case WM_DESTROY:
      m_running = false;
      PostQuitMessage(0);
      return 0;

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
      if (wParam <= 255) {
        m_keyDown[wParam] = true;
      }
      // Let Windows handle Alt+F4.
      if (message == WM_SYSKEYDOWN && wParam == VK_F4) {
        return DefWindowProcA(hwnd, message, wParam, lParam);
      }
      return 0;

    case WM_KEYUP:
    case WM_SYSKEYUP:
      if (wParam <= 255) {
        m_keyDown[wParam] = false;
      }
      return 0;

    case WM_LBUTTONDOWN:
      m_keyDown[VK_LBUTTON] = true;
      return 0;

    case WM_LBUTTONUP:
      m_keyDown[VK_LBUTTON] = false;
      return 0;

    case WM_RBUTTONDOWN:
      m_keyDown[VK_RBUTTON] = true;
      return 0;

    case WM_RBUTTONUP:
      m_keyDown[VK_RBUTTON] = false;
      return 0;

    case WM_MOUSEMOVE: {
      POINT currentPosition{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
      ClientToScreen(hwnd, &currentPosition);

      if (m_hasMousePosition) {
        m_mouseDeltaX += static_cast<float>(currentPosition.x - m_lastMousePosition.x);
        m_mouseDeltaY += static_cast<float>(currentPosition.y - m_lastMousePosition.y);
      }
      m_lastMousePosition = currentPosition;
      m_hasMousePosition = true;
      return 0;
    }

    default:
      return DefWindowProcA(hwnd, message, wParam, lParam);
  }
}

} // namespace Platform
