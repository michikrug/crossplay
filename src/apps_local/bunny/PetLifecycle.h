#pragma once

// What happens to the pet beyond daily care: hatching, the personality choice and
// growing up. The decisions only; the screens are BunnyActivity's. Freestanding,
// so host-tests/bunnypet drives it.

#include "PetCore.h"

// A new pet is an egg. It does not age until it hatches (pet_core_apply_environment).
inline PetCoreState petNewEgg() {
  PetCoreState egg = {};
  egg.stage = PetLifeStage::Egg;
  egg.growth = 0;  // taps so far, see petEggTaps()
  return egg;
}

// The taps an egg has had (0 to 2) are kept in its growth field: an egg has no growth, and
// hatching replaces the whole state, so the count needs no extra storage and no new save
// format. Anything else in that field (an egg saved before this) reads as no taps.
inline uint8_t petEggTaps(const PetCoreState& pet) {
  return pet.stage == PetLifeStage::Egg && pet.growth <= 2 ? static_cast<uint8_t>(pet.growth) : 0;
}

inline void petSetEggTaps(PetCoreState& pet, const uint8_t taps) { pet.growth = taps > 2 ? 2 : taps; }

// Egg -> a fresh hatchling (growth 10, love 18, as in Bunny). The clock stamps
// carry over: the next catch-up must measure from now, not from the factory zero.
inline void petHatch(PetCoreState& pet) {
  const uint32_t day = pet.current_day_key;
  const uint32_t stamp = pet.last_rtc_epoch_seconds;
  pet = PetCoreState{};
  pet.current_day_key = day;
  pet.last_rtc_epoch_seconds = stamp;
}

enum class PetStep : uint8_t {
  None,
  ChoosePersonality,  // the scores are too close: ask the owner
  Evolve,             // grown enough and well enough cared for: move up a stage
};

// Settles what is due after growth or care changed. A child at its growth limit
// takes the personality its scores clearly favour; only a near-tie is asked about.
// Updates evolution_ready; the caller applies the step.
inline PetStep petLifecycleStep(PetCoreState& pet, const PetCoreProfile& profile) {
  if (pet.stage == PetLifeStage::Child && pet.branch == PetPersonalityBranch::Undecided &&
      pet.growth >= pet_core_growth_limit(pet, profile)) {
    const PetPersonalityDecision decision = pet_core_personality_decision(pet);
    if (decision.automatic_branch == PetPersonalityBranch::Undecided) return PetStep::ChoosePersonality;
    pet_core_choose_personality(pet, decision.automatic_branch);
  }
  pet.evolution_ready = pet_core_can_evolve(pet, profile);
  return pet.evolution_ready ? PetStep::Evolve : PetStep::None;
}

// Leaving the app puts the rabbit to bed. Time away is simulated as offline minutes,
// and an awake rabbit would run its energy to zero in two hours and then lose a
// point of love every hour; a sleeping one regains energy and its fullness and joy
// stop at 30 and 35. An egg has nothing to put to bed.
inline void petTuckIn(PetCoreState& pet) {
  if (pet.stage == PetLifeStage::Egg) return;
  pet.activity = PetActivity::Sleeping;
}

// The care streaks worth a celebration.
inline uint16_t petStreakMilestone(const uint16_t streak) {
  return streak == 3U || streak == 7U || streak == 30U || streak == 100U ? streak : 0U;
}

// Days to celebrate after a feeding, petting or play, or 0. Only the first care of a day
// can advance the streak, and only a new lifetime best counts, so rebuilding a broken
// streak does not replay a milestone already earned. Pass the streak and best from
// before the action.
inline uint16_t petCareMilestone(const uint16_t streakBefore, const uint16_t bestBefore, const PetCoreState& after) {
  const bool dayStarted = after.care_streak != streakBefore;
  const bool newBest = after.care_streak > bestBefore;
  return dayStarted && newBest ? petStreakMilestone(after.care_streak) : 0U;
}

// Awake with nothing left: care is refused until it has slept.
inline bool petMustRest(const PetCoreState& pet) {
  return pet.stage != PetLifeStage::Egg && pet.activity != PetActivity::Sleeping && pet.needs.energy == 0U;
}

// Low enough that a nap is worth offering, but not yet forced.
inline bool petIsLowOnEnergy(const PetCoreState& pet) {
  return pet.stage != PetLifeStage::Egg && pet.activity != PetActivity::Sleeping && pet.needs.energy > 0U &&
         pet.needs.energy < 10U;
}

// Whether it may do its small idle actions: awake, and not so tired that Bunny stops them
// (under 10 energy, or none at all). Manual care still works either way.
inline bool petIdleAllowed(const PetCoreState& pet) {
  return pet.stage != PetLifeStage::Egg && pet.activity != PetActivity::Sleeping && !petMustRest(pet) &&
         !petIsLowOnEnergy(pet);
}

// A sleeper whose energy is full wakes itself. True when it did.
inline bool petWakeIfRested(PetCoreState& pet) {
  if (pet.activity != PetActivity::Sleeping || pet.needs.energy < 100U) return false;
  pet.activity = PetActivity::Idle;
  return true;
}
