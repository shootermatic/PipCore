#pragma once
#include <stdint.h>

namespace pipnotify {
// Two low-duty-cycle pulses every three seconds, beginning on each arrival.
// The radio driver's TX indication always takes priority over these pulses.
struct Pulse {
  static constexpr uint32_t PeriodMs = 3000;
  uint32_t arrival = 0;
  void received(uint32_t now) { arrival = now; }
  bool on(uint32_t now, bool unread) const {
    if (!unread) return false;
    const uint32_t elapsed = uint32_t(now - arrival) % PeriodMs;
    return elapsed < 100 || (elapsed >= 200 && elapsed < 300);
  }
};
inline bool ledLevel(bool transmitting, bool notification) {
  return transmitting || notification;
}
}
