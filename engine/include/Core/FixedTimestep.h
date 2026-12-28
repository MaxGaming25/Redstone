#pragma once

#include <algorithm>

namespace Core {

// Turns variable frame times into a whole number of fixed update steps.
class FixedTimestep {
public:
  explicit FixedTimestep(double step = 1.0 / 60.0, double maxFrame = 0.25)
      : step_(step), maxFrame_(maxFrame) {}

  int Advance(double frameSeconds) {
    accumulator_ += std::clamp(frameSeconds, 0.0, maxFrame_);
    int steps = 0;
    while (accumulator_ >= step_) {
      accumulator_ -= step_;
      ++steps;
    }
    return steps;
  }
  // How far we are between the last update and the next, from 0 to 1.
  [[nodiscard]] float Alpha() const { return static_cast<float>(accumulator_ / step_); }
  [[nodiscard]] float Step() const { return static_cast<float>(step_); }

private:
  double step_;
  double maxFrame_;
  double accumulator_ = 0.0;
};

}  // namespace Core
