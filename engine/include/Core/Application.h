#pragma once

#include "Core/IGame.h"

#include <string>

namespace Core {

struct AppConfig {
  int width = 1280;
  int height = 720;
  const char* title = "Redstone";
  std::wstring texturePath;  // Texture used by Renderer::DrawCube.
};

class Application {
public:
  int Run(IGame& game, const AppConfig& config = {});
};

}  // namespace Core
