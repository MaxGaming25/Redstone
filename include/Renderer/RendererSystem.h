#pragma once

#include <string>

namespace Renderer {

struct GraphicsConfig {
  bool enableXeSSUpscaling = false;
  bool enableXeSSLowLatency = false;
  bool enableXeSSFrameGeneration = false;
  bool enableXeSSMultiFrameGeneration = false;
  bool preferIntelPath = true;
};

class RendererSystem {
public:
  bool Initialize(const GraphicsConfig& config);
  void BeginFrame();
  void ExecuteFrameGraph();
  void EndFrame();
  void Shutdown();

  [[nodiscard]] std::string Status() const;

private:
  GraphicsConfig config_{};
  bool initialized_ = false;
  int frameCount_ = 0;
};

} // namespace Renderer
