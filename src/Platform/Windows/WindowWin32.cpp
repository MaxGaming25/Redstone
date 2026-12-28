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
  if (classAtom == 0) {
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

  if (m_cursorLocked && m_hwnd) {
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
  if (virtualKey < 0 || virtualKey > 255) {
    return false;
  }
  if (m_keyDown[virtualKey]) {
    return true;
  }
  const SHORT state = GetAsyncKeyState(virtualKey);
  return (state & 0x8000) != 0;
#else
  (void)virtualKey;
  return false;
#endif
}

void Window::GetMouseDelta(float& outDeltaX, float& outDeltaY) {
#ifdef _WIN32
  outDeltaX = m_mouseDeltaX;
  outDeltaY = m_mouseDeltaY;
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

void Window::PresentBgra(const std::uint32_t* pixels, int width, int height) const {
#ifdef _WIN32
  if (!m_hwnd || !pixels || width <= 0 || height <= 0) {
    return;
  }

  RECT client{};
  GetClientRect(m_hwnd, &client);

  BITMAPINFO bmi{};
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = width;
  bmi.bmiHeader.biHeight = -height;
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  bmi.bmiHeader.biCompression = BI_RGB;

  HDC dc = GetDC(m_hwnd);
  StretchDIBits(
      dc,
      0,
      0,
      client.right - client.left,
      client.bottom - client.top,
      0,
      0,
      width,
      height,
      pixels,
      &bmi,
      DIB_RGB_COLORS,
      SRCCOPY);
  ReleaseDC(m_hwnd, dc);
#else
  (void)pixels;
  (void)width;
  (void)height;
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

void Window::DrawOverlayText(const char* text, int x, int y, std::uint32_t rgb) const {
#ifdef _WIN32
  if (!m_hwnd || !text) {
    return;
  }

  HDC dc = GetDC(m_hwnd);
  SetBkMode(dc, TRANSPARENT);
  const COLORREF color = RGB((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
  SetTextColor(dc, color);
  TextOutA(dc, x, y, text, static_cast<int>(strlen(text)));
  ReleaseDC(m_hwnd, dc);
#else
  (void)text;
  (void)x;
  (void)y;
  (void)rgb;
#endif
}

void Window::SetCursorLock(bool lock) {
#ifdef _WIN32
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
