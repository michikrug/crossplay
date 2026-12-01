#pragma once

#include <cstdint>

#include "PetCore.h"

// The pet's two save slots on the SD card, /.crosspoint/bunny/pet_{0,1}.sav.
// All file access goes through HalStorage; the record logic is PetSave's.
class PetStore {
 public:
  // Newest valid slot into `state`. False when there is no usable save, which is
  // how a first run looks, and leaves `state` untouched.
  bool load(PetCoreState& state);

  // Writes the next slot. Call load() first so the sequence continues from the
  // card rather than restarting at 1 and losing to a stale slot.
  bool save(const PetCoreState& state, uint32_t nowEpoch);

 private:
  uint32_t sequence_ = 0;
};
