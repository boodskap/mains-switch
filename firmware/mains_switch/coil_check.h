// Finds a broken coil lead and a broken transistor, by looking at the transistor's end of the coil.
// It uses no Arduino code, so it can be tested on a computer.
//
//   transistor off, coil connected: the coil pulls that end up to 5 V, so the pin reads HIGH
//   transistor on:                  that end is near 0 V, so the pin reads LOW
//
// It sees the 5 V side only. It can't tell whether the relay's contacts moved.
#pragma once
#include <stdint.h>

#include "switch_logic.h"

namespace load {

enum class CoilFault : uint8_t {
  kNone,
  kNoCoil,      // LOW although off: lead broken or loose, fuse open, or the transistor stays on
  kNotDriving,  // HIGH although on: the transistor does not switch, the lead is shorted, or the
                // XIAO's D0 pin was not cut, so that the radio board holds it HIGH
};

constexpr uint32_t COIL_FAULT_MS = 500;  // longer than any bounce of a relay or a plug

class CoilCheck {
 public:
  // Asked often. A fault stays until the 5 V go away, because switching off would hide it.
  CoilFault look(bool power, bool driven, bool high, uint32_t now) {
    if (!power) {
      noCoil_(false, now, 0);
      notDriving_(false, now, 0);
      return fault_ = CoilFault::kNone;
    }
    const bool noCoil = noCoil_(!driven && !high, now, COIL_FAULT_MS);
    const bool notDriving = notDriving_(driven && high, now, COIL_FAULT_MS);
    if (fault_ == CoilFault::kNone && noCoil) fault_ = CoilFault::kNoCoil;
    if (fault_ == CoilFault::kNone && notDriving) fault_ = CoilFault::kNotDriving;
    return fault_;
  }

  // The transistor was on for a moment, too short for the relay, and the pin stayed HIGH.
  CoilFault stayedHigh() {
    if (fault_ == CoilFault::kNone) fault_ = CoilFault::kNotDriving;
    return fault_;
  }

 private:
  Lasting noCoil_, notDriving_;
  CoilFault fault_ = CoilFault::kNone;
};

}  // namespace load
