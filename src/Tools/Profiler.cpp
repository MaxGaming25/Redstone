#include "Tools/Profiler.h"

#include <sstream>

namespace Tools {

void Profiler::Initialize() {
  frameCount_ = 0;
}

void Profiler::BeginFrame() {
  ++frameCount_;
}

void Profiler::EndFrame() {}

std::string Profiler::Status() const {
  std::ostringstream ss;
  ss << "Profiler[frames=" << frameCount_ << "]";
  return ss.str();
}

} // namespace Tools
