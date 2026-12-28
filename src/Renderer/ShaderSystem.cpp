#include "Renderer/ShaderSystem.h"

#include <sstream>

namespace Renderer {

void ShaderSystem::CompileBootShaders() {
  shaderIds_.clear();
  shaderIds_.push_back("vs_main");
  shaderIds_.push_back("ps_pbr");
  shaderIds_.push_back("cs_tonemap");
  shaderIds_.push_back("cs_xess_bridge");
}

std::string ShaderSystem::Report() const {
  std::ostringstream ss;
  ss << "Shaders[compiled=" << shaderIds_.size() << "]";
  return ss.str();
}

} // namespace Renderer
