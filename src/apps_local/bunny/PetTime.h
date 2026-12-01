#pragma once

// Wall clock -> the core's environment snapshot. Elapsed pet time comes from the
// difference between two wall-clock readings; there are no RTC wake-ups. A clock
// that was never set (clockfloor::trusted) reads as invalid, so the pet does not
// age by months on a device whose RTC still holds the factory date.

#include <cstdint>

#include "../ClockFloor.h"
#include "PetCore.h"

// `offline` is true for the gap since the app was last open, which the core
// bounds and treats more gently than minutes the pet was watched.
inline PetEnvironmentSnapshot petEnvironment(const int64_t nowEpoch, const bool offline) {
  PetEnvironmentSnapshot snapshot = {};
  // The core keeps epoch seconds in 32 bits, which holds until 2106.
  if (clockfloor::trusted(nowEpoch) && nowEpoch <= INT64_C(0xFFFFFFFF)) {
    snapshot.rtc_valid = true;
    snapshot.rtc_epoch_seconds = static_cast<uint32_t>(nowEpoch);
    snapshot.elapsed_time_is_offline = offline;
  }
  return snapshot;
}
