#include "Core/Application.h"

#include "Core/FixedTimestep.h"
#include "Core/FrameStats.h"
#include "Platform/Window.h"

#include <objbase.h>

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <thread>

namespace Core {
namespace {

int RunLoop(IGame& game, const AppConfig& config) {
  using clock = std::chrono::steady_clock;

  Platform::Window window;
  if (!window.Create({config.width, config.height, config.title})) return 1;

  Renderer::Renderer renderer;
  const auto fail = [&] {
    window.SetCursorLock(false);
    MessageBoxA(nullptr, renderer.Error().c_str(), "Redstone renderer error", MB_OK | MB_ICONERROR);
    return 1;
  };
  std::filesystem::path texture = config.texturePath;
  if (texture.is_relative()) {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    texture = std::filesystem::path(exe).parent_path() / texture;
  }
  if (!renderer.Initialize(window.Handle(), texture.wstring())) return fail();

  game.Initialize();

  InputState input;
  FixedTimestep timestep;
  auto previous = clock::now();
  auto titleTime = previous;
  FrameStats stats;
  int warmup = 60;  // Frames ignored after a change, so startup hitches don't count.
  int lastWidth = 0;
  int lastHeight = 0;
  bool f2WasDown = false;
  bool f11WasDown = false;
  bool hadFocus = true;
  bool skipSample = false;

  while (window.PumpEvents() && !game.ShouldQuit()) {
    renderer.WaitForFrame();
    if (!window.PumpEvents()) break;  // Freshest input after waiting.

    const auto now = clock::now();
    const double elapsed = std::chrono::duration<double>(now - previous).count();
    previous = now;

    for (int key = 0; key < 256; ++key) input.SetKey(key, window.IsKeyDown(key));
    float dx = 0.0f;
    float dy = 0.0f;
    window.GetMouseDelta(dx, dy);
    input.AddMouse(dx, dy);

    // F2 toggles VSync, F11 toggles borderless fullscreen.
    const bool f2 = input.IsDown(VK_F2);
    const bool f11 = input.IsDown(VK_F11);
    if (f2 && !f2WasDown) {
      renderer.SetVSync(!renderer.VSync());
      stats.Reset();
      warmup = 60;
    }
    if (f11 && !f11WasDown) window.ToggleFullscreen();
    f2WasDown = f2;
    f11WasDown = f11;

    const int steps = timestep.Advance(elapsed);
    for (int i = 0; i < steps && !game.ShouldQuit(); ++i) {
      game.Update(timestep.Step(), input);
      input.EndStep();
    }
    window.SetCursorLock(window.HasFocus() && game.WantsCursorLock());

    int width = 0;
    int height = 0;
    window.GetClientSize(width, height);
    if (width <= 0 || height <= 0) {  // Minimized.
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
      continue;
    }
    if (!renderer.Resize(width, height) || !renderer.BeginFrame()) return fail();
    game.Render(renderer, timestep.Alpha());
    if (!renderer.EndFrame()) return fail();

    if (width != lastWidth || height != lastHeight) {
      lastWidth = width;
      lastHeight = height;
      stats.Reset();
      warmup = 60;
    }
    // Windows slows background windows down, so only focused frames are measured.
    const bool focused = window.HasFocus();
    if (focused && !hadFocus) warmup = 60;
    hadFocus = focused;
    if (warmup > 0) {
      --warmup;
    } else if (skipSample) {
      skipSample = false;  // This frame paid for computing the statistics.
    } else if (focused) {
      stats.Add(elapsed);
    }

    if (now - titleTime >= std::chrono::seconds(1)) {
      titleTime = now;
      const auto r = stats.Compute();
      char title[512];
      std::snprintf(title, sizeof(title),
                    "%s | %s | %dx%d | avg %.0f | 1%% low %.0f | 0.1%% low %.0f FPS | VSync %s (F2) | DX messages: %u",
                    game.Title().c_str(), renderer.GpuName().c_str(), width, height, r.average, r.low1, r.low01,
                    renderer.VSync() ? "on" : "off", renderer.DebugMessageCount());
      window.SetTitle(title);
      skipSample = true;
    }
  }

  game.Shutdown();
  window.SetCursorLock(false);
  return 0;
}

}  // namespace

int Application::Run(IGame& game, const AppConfig& config) {
  // Render at the monitor's real resolution when Windows display scaling is on.
  SetProcessDPIAware();
  const bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));  // Needed to load images.
  const int result = RunLoop(game, config);
  if (com) CoUninitialize();
  return result;
}

}  // namespace Core
