#pragma once

#include <string>

namespace Renderer {

class XeSSIntegration {
public:
  void Configure(bool upscaling, bool lowLatency, bool frameGen, bool multiFrameGen, bool intelPath);
  [[nodiscard]] std::string Status() const;

private:
  bool upscaling_ = false;
  bool lowLatency_ = false;
  bool frameGen_ = false;
  bool multiFrameGen_ = false;
  bool intelPath_ = true;
};

} // namespace Renderer
