#include "Renderer/FrameGraph.h"

#include <sstream>

namespace Renderer {

void FrameGraph::BuildDefaultGraph() {
  passes_.clear();
  passes_.push_back("DepthPrepass");
  passes_.push_back("GBuffer");
  passes_.push_back("Lighting");
  passes_.push_back("PostProcess");
  passes_.push_back("UI");
}

void FrameGraph::Execute() {
  // Execution is stubbed for now; pass list is tracked for diagnostics.
}

std::string FrameGraph::DebugSummary() const {
  std::ostringstream ss;
  ss << "FrameGraph[passes=" << passes_.size() << "]";
  return ss.str();
}

} // namespace Renderer
