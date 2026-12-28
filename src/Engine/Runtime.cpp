#include "Engine/Runtime.h"

#include <sstream>

namespace Engine {

bool Runtime::Initialize() {
  world_.Initialize();
  physics_.Initialize();
  character_.Initialize();

  Renderer::GraphicsConfig gfx;
  gfx.enableXeSSUpscaling = true;
  gfx.enableXeSSLowLatency = true;
  gfx.enableXeSSFrameGeneration = false;
  gfx.enableXeSSMultiFrameGeneration = false;
  gfx.preferIntelPath = true;

  renderer_.Initialize(gfx);
  frameGraph_.BuildDefaultGraph();
  shaders_.CompileBootShaders();
  xess_.Configure(true, true, false, false, true);

  audio_.Initialize();
  assets_.Initialize();
  profiler_.Initialize();
  debugOverlay_.Initialize();
  editor_.Initialize();
  optimizer_.Initialize();

  time_ = 0.0f;
  return true;
}

void Runtime::Update(float dt) {
  time_ += dt;

  profiler_.BeginFrame();
  world_.Tick(dt);
  physics_.Step(dt);
  character_.Tick(dt);

  renderer_.BeginFrame();
  frameGraph_.Execute();
  renderer_.ExecuteFrameGraph();
  renderer_.EndFrame();

  audio_.Tick(dt);
  assets_.Tick(dt);
  editor_.Tick(dt);
  optimizer_.Tick(dt);
  debugOverlay_.Tick(dt);
  profiler_.EndFrame();
}

void Runtime::Shutdown() {
  renderer_.Shutdown();
  audio_.Shutdown();
}

std::string Runtime::StatusLine() const {
  std::ostringstream ss;
  ss << world_.Status() << " | "
     << physics_.Status() << " | "
     << character_.Status() << " | "
     << shaders_.Report() << " | "
     << frameGraph_.DebugSummary() << " | "
     << xess_.Status() << " | "
     << assets_.Status() << " | "
     << audio_.Status() << " | "
     << profiler_.Status() << " | "
     << optimizer_.Status() << " | "
     << "t=" << time_;
  return ss.str();
}

} // namespace Engine
