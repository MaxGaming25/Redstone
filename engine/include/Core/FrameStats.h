#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <vector>

namespace Core {

// Frame time statistics over the most recent frames.
class FrameStats {
public:
  struct Result {
    double average = 0.0;  // FPS
    double low1 = 0.0;     // Average FPS of the slowest 1% of frames
    double low01 = 0.0;    // Average FPS of the slowest 0.1% of frames
    std::size_t frames = 0;
  };

  explicit FrameStats(std::size_t capacity = 30000) : capacity_(capacity) {
    times_.reserve(capacity_);
    sorted_.reserve(capacity_);
  }

  void Add(double seconds) {
    if (times_.size() < capacity_) {
      times_.push_back(seconds);
    } else {
      times_[next_] = seconds;
      next_ = (next_ + 1) % capacity_;
    }
  }
  void Reset() {
    times_.clear();
    next_ = 0;
  }

  Result Compute() {
    Result r;
    r.frames = times_.size();
    if (times_.empty()) return r;
    sorted_ = times_;
    std::sort(sorted_.begin(), sorted_.end(), std::greater<>());  // Slowest first.
    const auto fps = [&](std::size_t count) {
      double total = 0.0;
      for (std::size_t i = 0; i < count; ++i) total += sorted_[i];
      return total > 0.0 ? static_cast<double>(count) / total : 0.0;
    };
    r.average = fps(sorted_.size());
    r.low1 = fps(std::max<std::size_t>(1, sorted_.size() / 100));
    r.low01 = fps(std::max<std::size_t>(1, sorted_.size() / 1000));
    return r;
  }

private:
  std::size_t capacity_;
  std::size_t next_ = 0;
  std::vector<double> times_;
  std::vector<double> sorted_;
};

}  // namespace Core
