#pragma once

#include "Assets/AssetPipeline.h"
#include "Audio/AudioSystem.h"
#include "Engine/World.h"
#include "Physics/CharacterController.h"
#include "Physics/PhysicsWorld.h"
#include "Renderer/FrameGraph.h"
#include "Renderer/RendererSystem.h"
#include "Renderer/ShaderSystem.h"
#include "Renderer/XeSSIntegration.h"
#include "Tools/DebugOverlay.h"
#include "Tools/EditorShell.h"
#include "Tools/Optimizer.h"
#include "Tools/Profiler.h"

#include <string>

namespace Engine {

class Runtime {
public:
  bool Initialize();
  void Update(float dt);
  void Shutdown();

  [[nodiscard]] std::string StatusLine() const;

private:
  World world_;
  Physics::PhysicsWorld physics_;
  Physics::CharacterController character_;
  Renderer::RendererSystem renderer_;
  Renderer::FrameGraph frameGraph_;
  Renderer::ShaderSystem shaders_;
  Renderer::XeSSIntegration xess_;
  Audio::AudioSystem audio_;
  Assets::AssetPipeline assets_;
  Tools::Profiler profiler_;
  Tools::DebugOverlay debugOverlay_;
  Tools::EditorShell editor_;
  Tools::Optimizer optimizer_;

  float time_ = 0.0f;
};

} // namespace Engine
