#pragma once

#include <string>
#include <vector>

namespace Renderer {

class ShaderSystem {
public:
  void CompileBootShaders();
  [[nodiscard]] std::string Report() const;

private:
  std::vector<std::string> shaderIds_;
};

} // namespace Renderer
