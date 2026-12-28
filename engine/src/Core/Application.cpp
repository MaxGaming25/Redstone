#include "Core/Application.h"

#include "Core/FixedTimestep.h"
#include "Platform/Window.h"

#include <objbase.h>

#include <chrono>
#include <cstdio>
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
  if (!renderer.Initialize(window.Handle(), config.texturePath)) return fail();

  game.Initialize();

  InputState input;
  FixedTimestep timestep;
  auto previous = clock::now();
  auto statsStart = previous;
  int frames = 0;

  while (window.PumpEvents() && !game.ShouldQuit()) {
    const auto now = clock::now();
    const double elapsed = std::chrono::duration<double>(now - previous).count();
    previous = now;

    for (int key = 0; key < 256; ++key) input.SetKey(key, window.IsKeyDown(key));
    float dx = 0.0f;
    float dy = 0.0f;
    window.GetMouseDelta(dx, dy);
    input.AddMouse(dx, dy);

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
    game.Render(renderer);
    if (!renderer.EndFrame()) return fail();

    ++frames;
    const double statsSeconds = std::chrono::duration<double>(now - statsStart).count();
    if (statsSeconds >= 0.5) {
      char title[512];
      std::snprintf(title, sizeof(title), "%s | %s | %dx%d | %.2f ms (%.0f FPS) | DX debug messages: %u",
                    game.Title().c_str(), renderer.GpuName().c_str(), width, height,
                    1000.0 * statsSeconds / frames, frames / statsSeconds, renderer.DebugMessageCount());
      window.SetTitle(title);
      frames = 0;
      statsStart = now;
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
