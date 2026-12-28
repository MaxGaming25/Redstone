#pragma once

#include <string>

namespace Audio {

class AudioSystem {
public:
  void Initialize();
  void Tick(float dt);
  void Shutdown();
  [[nodiscard]] std::string Status() const;

private:
  bool initialized_ = false;
  int activeVoices_ = 0;
};

} // namespace Audio
