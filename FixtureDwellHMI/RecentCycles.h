#pragma once
#include <stdint.h>

// RAM-only rolling sample of the latest completed decisions.
enum Outcome : uint8_t { EARLY, READY, TIMEOUT };
struct Cycle { uint32_t sequence, elapsed; Outcome outcome; };
struct WindowStats {
  uint8_t count, ready, measured;
  uint32_t meanMs;
  uint8_t readyPercent() const {
    return count ? (uint8_t)((100U * ready + count / 2U) / count) : 0;
  }
};
class RecentCycles {
 public:
  static constexpr uint8_t CAPACITY = 10;
  void add(Cycle cycle) {
    if (count_ < CAPACITY) ++count_;
    for (uint8_t i = count_ - 1; i > 0; --i) records_[i] = records_[i - 1];
    records_[0] = cycle;
  }
  uint8_t count() const { return count_; }
  // Caller must check index < count().
  const Cycle &at(uint8_t index) const { return records_[index]; }
  WindowStats stats() const {
    WindowStats s = {count_, 0, 0, 0};
    uint64_t total = 0;
    for (uint8_t i = 0; i < count_; ++i) {
      const Cycle &c = records_[i];
      if (c.outcome == READY) ++s.ready;
      // A timeout is a capped observation, not a measured completed dwell.
      if (c.outcome != TIMEOUT) { ++s.measured; total += c.elapsed; }
    }
    if (s.measured) s.meanMs = (uint32_t)(total / s.measured);
    return s;
  }
 private:
  Cycle records_[CAPACITY] = {};
  uint8_t count_ = 0;
};
