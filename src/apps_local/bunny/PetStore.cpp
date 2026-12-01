#include "PetStore.h"

#include <HalStorage.h>
#include <Logging.h>

#include <cstdio>

#include "PetSave.h"

namespace {

// Two records live on the stack at once (see the sizing rule in CLAUDE.md).
static_assert(sizeof(PetSaveRecord) * kPetSaveSlotCount <= 256, "save records must stay under the 256-byte stack rule");

void slotPath(const size_t slot, char (&path)[40]) {
  snprintf(path, sizeof(path), "/.crosspoint/bunny/pet_%u.sav", static_cast<unsigned>(slot));
}

// An unreadable or short slot becomes an invalid record rather than an error:
// the other slot may still hold the pet.
PetSaveRecord readSlot(const size_t slot) {
  PetSaveRecord record = {};
  record.magic = 0U;
  char path[40];
  slotPath(slot, path);
  HalFile file;
  if (!Storage.openFileForRead("BNY", path, file)) return record;
  PetSaveRecord read = {};
  if (file.read(&read, sizeof(read)) == static_cast<int>(sizeof(read))) record = read;
  return record;
}

}  // namespace

namespace {
constexpr char kSettingsPath[] = "/.crosspoint/bunny/settings.bin";
}

bool PetStore::loadSettings(BunnySettings& s) {
  HalFile file;
  if (!Storage.openFileForRead("BNY", kSettingsPath, file)) return false;
  uint8_t bytes[kBunnySettingsBytes];
  if (file.read(bytes, sizeof(bytes)) != static_cast<int>(sizeof(bytes))) return false;
  return bunnySettingsDecode(bytes, s);
}

bool PetStore::saveSettings(const BunnySettings& s) {
  uint8_t bytes[kBunnySettingsBytes];
  bunnySettingsEncode(s, bytes);
  if (!Storage.ensureDirectoryExists("/.crosspoint/bunny")) return false;
  HalFile file;
  if (!Storage.openFileForWrite("BNY", kSettingsPath, file) || file.write(bytes, sizeof(bytes)) != sizeof(bytes)) {
    LOG_ERR("BNY", "Settings not saved");
    return false;
  }
  return true;
}

bool PetStore::loadPlan(PetOutingPlan& plan) {
  HalFile file;
  if (!Storage.openFileForRead("BNY", "/.crosspoint/bunny/outing.bin", file)) return false;
  uint8_t bytes[kPetOutingPlanBytes];
  if (file.read(bytes, sizeof(bytes)) != static_cast<int>(sizeof(bytes))) return false;
  return pet_outing_plan_decode(bytes, plan);
}

bool PetStore::savePlan(const PetOutingPlan& plan) {
  uint8_t bytes[kPetOutingPlanBytes];
  pet_outing_plan_encode(plan, bytes);
  if (!Storage.ensureDirectoryExists("/.crosspoint/bunny")) return false;
  HalFile file;
  if (!Storage.openFileForWrite("BNY", "/.crosspoint/bunny/outing.bin", file) ||
      file.write(bytes, sizeof(bytes)) != sizeof(bytes)) {
    LOG_ERR("BNY", "Outing plan not saved");
    return false;
  }
  return true;
}

bool PetStore::load(PetCoreState& state) {
  PetSaveRecord records[kPetSaveSlotCount];
  for (size_t i = 0; i < kPetSaveSlotCount; ++i) records[i] = readSlot(i);
  const int newest = pet_save_select_newest(records, kPetSaveSlotCount);
  if (newest < 0) return false;
  state = records[newest].state;
  sequence_ = records[newest].sequence;
  return true;
}

bool PetStore::save(const PetCoreState& state, const uint32_t nowEpoch) {
  PetSaveRecord records[kPetSaveSlotCount];
  for (size_t i = 0; i < kPetSaveSlotCount; ++i) records[i] = readSlot(i);
  const size_t slot = pet_save_select_write_slot(records, kPetSaveSlotCount);

  const PetSaveRecord record = pet_save_make_record(state, sequence_ + 1U, nowEpoch);
  char path[40];
  slotPath(slot, path);
  if (!Storage.ensureDirectoryExists("/.crosspoint/bunny")) {
    LOG_ERR("BNY", "Cannot create save directory");
    return false;
  }
  HalFile file;
  if (!Storage.openFileForWrite("BNY", path, file) || file.write(&record, sizeof(record)) != sizeof(record)) {
    LOG_ERR("BNY", "Save failed: %s", path);
    return false;
  }
  sequence_ = record.sequence;
  return true;
}
