#include "Renderer/RendererSystem.h"

#include "Renderer/FrameGraph.h"
#include "Renderer/ShaderSystem.h"
#include "Renderer/XeSSIntegration.h"

#include <sstream>

namespace Renderer {

bool RendererSystem::Initialize(const GraphicsConfig& config) {
  config_ = config;
  initialized_ = true;
  frameCount_ = 0;
  return true;
}

void RendererSystem::BeginFrame() {
  if (!initialized_) {
    return;
  }
  ++frameCount_;
}

void RendererSystem::ExecuteFrameGraph() {
  if (!initialized_) {
    return;
  }
}

void RendererSystem::EndFrame() {
  if (!initialized_) {
    return;
  }
}

void RendererSystem::Shutdown() {
  initialized_ = false;
}

std::string RendererSystem::Status() const {
  std::ostringstream ss;
  ss << "Renderer[DX12/Vulkan-Ready] frame=" << frameCount_
     << " XeSS(U=" << (config_.enableXeSSUpscaling ? "1" : "0")
     << " LL=" << (config_.enableXeSSLowLatency ? "1" : "0")
     << " FG=" << (config_.enableXeSSFrameGeneration ? "1" : "0")
     << " MFG=" << (config_.enableXeSSMultiFrameGeneration ? "1" : "0")
     << ") IntelPath=" << (config_.preferIntelPath ? "1" : "0");
  return ss.str();
}

} // namespace Renderer
