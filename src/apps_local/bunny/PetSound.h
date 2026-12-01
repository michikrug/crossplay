#pragma once

// Which sound the rabbit makes, from what is visible. The rules are Sticky Bunny's
// desktop_pet_sound_cues (MIT, https://github.com/limengdu/reTerminal_Sticky_Bunny):
// eating, petting and playing each have a cue; a spoken line takes its voice from the
// rabbit's mood, then its personality, then how close it is to you; a need is announced
// once per episode rather than on every idle frame. Freestanding and host-tested.

#include <cstdint>

#include "PetCore.h"
#include "PetLifecycle.h"

enum class BunnySoundId : uint8_t {
  None,
  Hatch,
  Eat,
  CooShy,
  CooWarm,
  Play,
  PlayTired,
  VoiceShy,
  VoiceWarm,
  VoiceClose,
  VoiceHungry,
  VoiceTired,
  VoiceSad,
  VoiceFoodie,
  VoiceAffectionate,
  VoiceActive,
  Sleep,
  Wake,
};

// `variant` shifts the pitch of the whole cue (0 as written, 1 a little higher, 2 a little
// lower), so the same cue does not sound identical every time.
struct PetSoundCue {
  BunnySoundId id = BunnySoundId::None;
  uint8_t variant = 0;
  bool audible() const { return id != BunnySoundId::None; }
};

enum class PetPerformance : uint8_t { Eating, ReceivingPet, Playing, Speaking, FallingAsleep, Waking };

// The same line gets the same pitch every time: Bunny hashes the text it is showing.
inline uint8_t petSoundVariant(const char* message) {
  uint32_t hash = 2166136261U;
  if (message != nullptr) {
    for (const char* c = message; *c != '\0'; ++c) {
      hash ^= static_cast<uint8_t>(*c);
      hash *= 16777619U;
    }
  }
  return static_cast<uint8_t>(hash % 3U);
}

// The voice for a spoken line: a need or a sulk first, then the personality of a youth or
// adult, then how well it knows you.
inline BunnySoundId petSpeakingVoice(const PetCoreState& pet) {
  switch (pet_core_mood(pet)) {
    case PetMood::Hungry:
      return BunnySoundId::VoiceHungry;
    case PetMood::Tired:
      return BunnySoundId::VoiceTired;
    case PetMood::Sad:
    case PetMood::Upset:
    case PetMood::Miserable:
      return BunnySoundId::VoiceSad;
    default:
      break;
  }
  if (pet.stage == PetLifeStage::Youth || pet.stage == PetLifeStage::Adult) {
    switch (pet.branch) {
      case PetPersonalityBranch::Foodie:
        return BunnySoundId::VoiceFoodie;
      case PetPersonalityBranch::Affectionate:
        return BunnySoundId::VoiceAffectionate;
      case PetPersonalityBranch::Active:
        return BunnySoundId::VoiceActive;
      default:
        break;
    }
  }
  if (pet.bond < 35U) return BunnySoundId::VoiceShy;
  if (pet.bond < 70U) return BunnySoundId::VoiceWarm;
  return BunnySoundId::VoiceClose;
}

// `message` is the line on screen, for the pitch. Call after the action has changed the pet:
// playing is "tired" by the energy it leaves.
inline PetSoundCue petSoundFor(const PetCoreState& pet, const PetPerformance performance, const char* message) {
  // An exhausted rabbit only sighs, whatever it was asked to do.
  if (petMustRest(pet) && performance != PetPerformance::FallingAsleep && performance != PetPerformance::Waking) {
    return {BunnySoundId::VoiceTired, 0};
  }
  switch (performance) {
    case PetPerformance::Eating:
      return {BunnySoundId::Eat, 0};
    case PetPerformance::ReceivingPet:
      return {pet.bond < 35U ? BunnySoundId::CooShy : BunnySoundId::CooWarm, petSoundVariant(message)};
    case PetPerformance::Playing:
      return {petIsLowOnEnergy(pet) ? BunnySoundId::PlayTired : BunnySoundId::Play, petSoundVariant(message)};
    case PetPerformance::Speaking:
      return {petSpeakingVoice(pet), petSoundVariant(message)};
    case PetPerformance::FallingAsleep:
      return {BunnySoundId::Sleep, 0};
    case PetPerformance::Waking:
      return {BunnySoundId::Wake, 0};
  }
  return {};
}

// A hungry or exhausted rabbit says so once, not on every idle frame: the flag stays set
// until the need is met again.
struct PetNeedAlerts {
  bool hungerAnnounced = false;
  bool emptyEnergyAnnounced = false;
};

inline void petRearmAlerts(const PetCoreState& pet, PetNeedAlerts& alerts) {
  if (pet.needs.food > 30U) alerts.hungerAnnounced = false;
  if (pet.needs.energy > 0U) alerts.emptyEnergyAnnounced = false;
}

inline PetSoundCue petHungerOnce(const PetCoreState& pet, PetNeedAlerts& alerts) {
  petRearmAlerts(pet, alerts);
  if (pet.needs.food > 30U || alerts.hungerAnnounced) return {};
  alerts.hungerAnnounced = true;
  return {BunnySoundId::VoiceHungry, static_cast<uint8_t>(pet.day % 3U)};
}

inline PetSoundCue petEmptyEnergyOnce(const PetCoreState& pet, PetNeedAlerts& alerts) {
  petRearmAlerts(pet, alerts);
  if (pet.stage == PetLifeStage::Egg || pet.activity == PetActivity::Sleeping || pet.needs.energy > 0U ||
      alerts.emptyEnergyAnnounced) {
    return {};
  }
  alerts.emptyEnergyAnnounced = true;
  return {BunnySoundId::VoiceTired, static_cast<uint8_t>(pet.day % 3U)};
}
