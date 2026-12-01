#pragma once

// The two switches on the Bunny home screen, kept in a four-byte file beside the
// pet's saves. Freestanding so the codec is host-tested.

#include <cstddef>
#include <cstdint>

struct BunnySettings {
  // Off by default: the buzzer is loud in a quiet room, and most boards have none.
  bool sound = false;
  // Each idle action is two screen refreshes, so it is a battery cost the owner can drop.
  bool animation = true;
};

constexpr size_t kBunnySettingsBytes = 4;

inline void bunnySettingsEncode(const BunnySettings& s, uint8_t (&out)[kBunnySettingsBytes]) {
  out[0] = 'B';
  out[1] = 'S';
  out[2] = s.sound ? 1 : 0;
  out[3] = s.animation ? 1 : 0;
}

// False for anything that is not a settings file; `s` keeps its defaults then.
inline bool bunnySettingsDecode(const uint8_t (&in)[kBunnySettingsBytes], BunnySettings& s) {
  if (in[0] != 'B' || in[1] != 'S' || in[2] > 1 || in[3] > 1) return false;
  s.sound = in[2] == 1;
  s.animation = in[3] == 1;
  return true;
}
