#include "Audio/AudioSystem.h"

#include <sstream>

namespace Audio {

void AudioSystem::Initialize() {
  initialized_ = true;
  activeVoices_ = 16;
}

void AudioSystem::Tick(float) {
  if (!initialized_) {
    return;
  }
}

void AudioSystem::Shutdown() {
  initialized_ = false;
  activeVoices_ = 0;
}

std::string AudioSystem::Status() const {
  std::ostringstream ss;
  ss << "Audio[init=" << (initialized_ ? "1" : "0") << " voices=" << activeVoices_ << "]";
  return ss.str();
}

} // namespace Audio
