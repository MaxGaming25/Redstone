#pragma once

#include <string>

namespace Tools {

class Profiler {
public:
  void Initialize();
  void BeginFrame();
  void EndFrame();
  [[nodiscard]] std::string Status() const;

private:
  int frameCount_ = 0;
};

} // namespace Tools
