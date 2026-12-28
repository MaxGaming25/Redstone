#pragma once

#include <string>
#include <vector>

namespace Renderer {

class FrameGraph {
public:
  void BuildDefaultGraph();
  void Execute();
  [[nodiscard]] std::string DebugSummary() const;

private:
  std::vector<std::string> passes_;
};

} // namespace Renderer
