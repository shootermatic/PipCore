#pragma once
#include <stdint.h>

namespace pippair {
struct Flow {
  enum Phase : uint8_t { Normal, Waiting, Success };
  Phase phase = Normal;
  uint32_t started = 0;
  static constexpr uint32_t VisibleMs = 120000;
  static constexpr uint32_t SuccessMs = 2000;
  void begin(bool enabled, bool validPin, bool bonded, bool authenticated, uint32_t now) {
    phase = enabled && validPin && !bonded && !authenticated ? Waiting : Normal;
    started = now;
  }
  void update(bool enabled, bool authenticated, uint32_t now) {
    if (phase == Waiting) {
      if (!enabled) phase = Normal;
      else if (authenticated) { phase = Success; started = now; }
    } else if (phase == Success && uint32_t(now - started) >= SuccessMs) phase = Normal;
  }
  // A skip is for this boot only; the BLE stack owns persistent bond storage.
  void skip() { phase = Normal; }
  bool keepAwake(uint32_t now) const {
    return phase == Success || (phase == Waiting && uint32_t(now - started) < VisibleMs);
  }
};
}
