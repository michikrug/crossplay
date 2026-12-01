#include "PetSave.h"

uint16_t pet_save_checksum(const uint8_t* data, size_t size) {
  if (data == nullptr) return 0U;
  uint16_t sum = 0xFFFFU;
  for (size_t i = 0U; i < size; ++i) {
    sum ^= data[i];
    sum = static_cast<uint16_t>((sum << 3U) | (sum >> 13U));
    sum = static_cast<uint16_t>(sum + data[i]);
  }
  return sum;
}

PetSaveRecord pet_save_make_record(const PetCoreState& state, const uint32_t sequence,
                                   const uint32_t saved_epoch_seconds) {
  PetSaveRecord record = {};
  record.state = state;
  record.sequence = sequence;
  record.saved_epoch_seconds = saved_epoch_seconds;
  record.checksum = pet_save_checksum(reinterpret_cast<const uint8_t*>(&record.state), sizeof(record.state));
  return record;
}

bool pet_save_validate(const PetSaveRecord& record) {
  return record.magic == kPetSaveMagic && record.format_version == kPetSaveFormatVersion &&
         record.state_size == sizeof(PetCoreState) && record.state.version == kPetCoreStateVersion &&
         record.checksum == pet_save_checksum(reinterpret_cast<const uint8_t*>(&record.state), sizeof(record.state));
}

bool pet_save_sequence_newer(const uint32_t candidate, const uint32_t current) {
  return static_cast<int32_t>(candidate - current) > 0;
}

int pet_save_select_newest(const PetSaveRecord* records, const size_t count) {
  int newest = -1;
  for (size_t i = 0U; i < count; ++i) {
    if (!pet_save_validate(records[i])) continue;
    if (newest < 0 || pet_save_sequence_newer(records[i].sequence, records[newest].sequence)) {
      newest = static_cast<int>(i);
    }
  }
  return newest;
}

size_t pet_save_select_write_slot(const PetSaveRecord* records, const size_t count) {
  for (size_t i = 0U; i < count; ++i) {
    if (!pet_save_validate(records[i])) return i;
  }
  size_t oldest = 0U;
  for (size_t i = 1U; i < count; ++i) {
    if (pet_save_sequence_newer(records[oldest].sequence, records[i].sequence)) oldest = i;
  }
  return oldest;
}
