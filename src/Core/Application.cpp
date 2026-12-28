#include "Core/Application.h"

#include "Game/FpsVisualGame.h"
#include "Platform/Window.h"

#include <chrono>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace Core {

int Application::Run() {
  using clock = std::chrono::steady_clock;
  constexpr std::chrono::milliseconds targetFrame(16);

  Platform::Window window;
  Platform::WindowDesc desc;
  desc.width = 1280;
  desc.height = 720;
  desc.title = "Max's Redstone FPS";

  if (!window.Create(desc)) {
    return 1;
  }

  int width = 0;
  int height = 0;
  if (!window.GetClientSize(width, height)) {
    return 1;
  }

  std::vector<std::uint32_t> frame(static_cast<size_t>(width) * static_cast<size_t>(height), 0);

  Game::FpsVisualGame game;
  game.Initialize();
  game.Resize(width, height);

  int titleTick = 0;

  bool prevB = false, prevN = false, prevM = false, prevV = false;
  bool prevQDown = false, prevQUp = false;
  bool prev1 = false, prev2 = false, prev3 = false, prev4 = false, prev5 = false;
  bool prevEsc = false, prevF1 = false, prevP = false, prevTab = false, prevO = false;
  bool prevUp = false, prevDown = false, prevEnter = false, prevSpace = false, prevLmb = false;
  bool prevWMenu = false, prevSMenu = false;
  bool prevF10 = false;

  while (window.PumpEvents() && !game.ShouldQuit()) {
    const auto frameStart = clock::now();

    int newW = width;
    int newH = height;
    if (window.GetClientSize(newW, newH) && (newW != width || newH != height)) {
      width = newW;
      height = newH;
      frame.assign(static_cast<size_t>(width) * static_cast<size_t>(height), 0);
      game.Resize(width, height);
    }

    float mdx = 0.0f;
    float mdy = 0.0f;
    window.GetMouseDelta(mdx, mdy);
    (void)mdy;

    Game::VisualInput input;
#ifdef _WIN32
    const bool wNow = window.IsKeyDown('W');
    const bool sNow = window.IsKeyDown('S');
    input.moveForward = wNow;
    input.moveBack = sNow;
    input.strafeLeft = window.IsKeyDown('A');
    input.strafeRight = window.IsKeyDown('D');
    input.sprint = window.IsKeyDown(VK_SHIFT);
    input.fire = window.IsKeyDown(VK_LBUTTON);
    input.reload = window.IsKeyDown('R');

    const bool bNow = window.IsKeyDown('B');
    const bool nNow = window.IsKeyDown('N');
    const bool mNow = window.IsKeyDown('M');
    const bool vNow = window.IsKeyDown('V');
    input.buySmg = bNow && !prevB;
    input.buyRifle = nNow && !prevN;
    input.buyShotgun = mNow && !prevM;
    input.buySniper = vNow && !prevV;
    prevB = bNow;
    prevN = nNow;
    prevM = mNow;
    prevV = vNow;

    const bool qDnNow = window.IsKeyDown(VK_OEM_4); // [
    const bool qUpNow = window.IsKeyDown(VK_OEM_6); // ]
    input.qualityDown = qDnNow && !prevQDown;
    input.qualityUp = qUpNow && !prevQUp;
    prevQDown = qDnNow;
    prevQUp = qUpNow;

    const bool oneNow = window.IsKeyDown('1');
    const bool twoNow = window.IsKeyDown('2');
    const bool threeNow = window.IsKeyDown('3');
    const bool fourNow = window.IsKeyDown('4');
    const bool fiveNow = window.IsKeyDown('5');
    if (oneNow && !prev1) input.selectSlot = 1;
    if (twoNow && !prev2) input.selectSlot = 2;
    if (threeNow && !prev3) input.selectSlot = 3;
    if (fourNow && !prev4) input.selectSlot = 4;
    if (fiveNow && !prev5) input.selectSlot = 5;
    prev1 = oneNow;
    prev2 = twoNow;
    prev3 = threeNow;
    prev4 = fourNow;
    prev5 = fiveNow;

    const bool escNow = window.IsKeyDown(VK_ESCAPE);
    const bool f1Now = window.IsKeyDown(VK_F1);
    const bool pNow = window.IsKeyDown('P');
    const bool tabNow = window.IsKeyDown(VK_TAB);
    const bool oNow = window.IsKeyDown('O');
    const bool upNow = window.IsKeyDown(VK_UP);
    const bool downNow = window.IsKeyDown(VK_DOWN);
    const bool enterNow = window.IsKeyDown(VK_RETURN);
    const bool spaceNow = window.IsKeyDown(VK_SPACE);
    const bool lmbNow = window.IsKeyDown(VK_LBUTTON);
    const bool f10Now = window.IsKeyDown(VK_F10);

    input.toggleMenu = (escNow && !prevEsc) || (f1Now && !prevF1) || (pNow && !prevP);
    input.toggleShop = (tabNow && !prevTab) || (oNow && !prevO);
    input.menuPrev = (upNow && !prevUp) || (wNow && !prevWMenu);
    input.menuNext = (downNow && !prevDown) || (sNow && !prevSMenu);
    input.menuApply = (enterNow && !prevEnter) || (spaceNow && !prevSpace) || (lmbNow && !prevLmb);
    input.quitNow = f10Now && !prevF10;

    prevEsc = escNow;
    prevF1 = f1Now;
    prevP = pNow;
    prevTab = tabNow;
    prevO = oNow;
    prevUp = upNow;
    prevDown = downNow;
    prevEnter = enterNow;
    prevSpace = spaceNow;
    prevLmb = lmbNow;
    prevWMenu = wNow;
    prevSMenu = sNow;
    prevF10 = f10Now;
#endif
    input.mouseDeltaX = mdx;

    game.Update(1.0f / 60.0f, input);

    window.SetCursorLock(!game.IsUiOpen());

    game.Render(frame.data(), width, height);
    window.PresentBgra(frame.data(), width, height);

    const auto overlay = game.OverlayLines();
    int y = 12;
    for (const auto& line : overlay) {
      window.DrawOverlayText(line.c_str(), 12, y, 0xF0F4FF);
      y += 18;
    }

    if (++titleTick >= 8) {
      titleTick = 0;
      const std::string title = game.HudText();
      window.SetTitle(title.c_str());
    }

    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(clock::now() - frameStart);
    if (elapsed < targetFrame) {
      std::this_thread::sleep_for(targetFrame - elapsed);
    }
  }

  window.SetCursorLock(false);
  return 0;
}

} // namespace Core
