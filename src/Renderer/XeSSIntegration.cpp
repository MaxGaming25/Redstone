#include "Renderer/XeSSIntegration.h"

#include <sstream>

namespace Renderer {

void XeSSIntegration::Configure(bool upscaling, bool lowLatency, bool frameGen, bool multiFrameGen, bool intelPath) {
  upscaling_ = upscaling;
  lowLatency_ = lowLatency;
  frameGen_ = frameGen;
  multiFrameGen_ = multiFrameGen;
  intelPath_ = intelPath;
}

std::string XeSSIntegration::Status() const {
  std::ostringstream ss;
  ss << "XeSS[upscale=" << (upscaling_ ? "1" : "0")
     << " lowLatency=" << (lowLatency_ ? "1" : "0")
     << " fg=" << (frameGen_ ? "1" : "0")
     << " mfg=" << (multiFrameGen_ ? "1" : "0")
     << " intel=" << (intelPath_ ? "1" : "0") << "]";
  return ss.str();
}

} // namespace Renderer
