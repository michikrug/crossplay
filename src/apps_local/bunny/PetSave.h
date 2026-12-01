#pragma once

// Two-slot checksummed save record, ported from Sticky Bunny's pet_save_record
// (MIT; itself adapted from esp32-artoria-tamagotchi's SaveManager). A torn write
// can only damage the slot being written, so the other still holds the last pet.
// Freestanding: the SD file I/O is PetStore's.

#include <cstddef>
#include <cstdint>

#include "PetCore.h"

constexpr uint32_t kPetSaveMagic = 0x53504554U;
constexpr uint16_t kPetSaveFormatVersion = 1U;
constexpr size_t kPetSaveSlotCount = 2U;

struct PetSaveRecord {
  uint32_t magic = kPetSaveMagic;
  uint16_t format_version = kPetSaveFormatVersion;
  uint16_t state_size = sizeof(PetCoreState);
  uint16_t checksum = 0U;
  uint16_t reserved = 0U;
  uint32_t sequence = 0U;
  uint32_t saved_epoch_seconds = 0U;
  PetCoreState state = {};
};

uint16_t pet_save_checksum(const uint8_t* data, size_t size);
PetSaveRecord pet_save_make_record(const PetCoreState& state, uint32_t sequence, uint32_t saved_epoch_seconds);
bool pet_save_validate(const PetSaveRecord& record);

// Sequence numbers wrap, so "newer" is a signed distance rather than a compare.
bool pet_save_sequence_newer(uint32_t candidate, uint32_t current);

// Index of the newest valid slot, or -1 when none is valid.
int pet_save_select_newest(const PetSaveRecord* records, size_t count);

// The slot to overwrite next: an invalid one first, else the oldest.
size_t pet_save_select_write_slot(const PetSaveRecord* records, size_t count);
