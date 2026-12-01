#pragma once

// The line the home screen prefers over the general chatter in PetDialogue: what
// the pet needs, why it is not growing yet, or, for a settled youth or adult, a
// line in the voice of its personality. The wording and order are Sticky Bunny's
// (MIT, https://github.com/limengdu/reTerminal_Sticky_Bunny). Freestanding.

#include <cstdint>

#include "PetCore.h"
#include "PetDialogue.h"
#include "PetLifecycle.h"

// What an exhausted rabbit says when asked to eat, talk or play; nullptr when it is not
// exhausted. Only petting it, or the ENERGY button, puts it to bed.
inline const char* petTooTiredLine(const PetCoreState& pet) {
  return petMustRest(pet) ? "TOO TIRED. TUCK ME IN FIRST." : nullptr;
}

// What the rabbit says when talked to, in Bunny's order: what it needs right now,
// then, for a youth or adult, a line in its personality's voice (a closer one from
// love 70), then conversation matched to love. Never nullptr. Talking changes no
// stats; it only takes a line from the dialogue history.
inline const char* petPersonalityTalk(const PetCoreState& pet) {
  if (pet.stage != PetLifeStage::Youth && pet.stage != PetLifeStage::Adult) return nullptr;
  const bool adult = pet.stage == PetLifeStage::Adult;
  const bool close = pet.bond >= 70U;
  switch (pet.branch) {
    case PetPersonalityBranch::Foodie:
      return adult ? (close ? "YOU MADE EVERY SHARED MEAL SPECIAL." : "I LEARNED A NEW RECIPE FOR US.")
                   : (close ? "I SAVED MY FAVORITE SNACK FOR YOU." : "WANT TO SHARE A SNACK?");
    case PetPersonalityBranch::Affectionate:
      return adult ? (close ? "WE GREW UP SIDE BY SIDE." : "THIS HOME FEELS WARM WITH YOU.")
                   : (close ? "YOU'RE MY SAFEST PLACE." : "CAN I STAY CLOSE?");
    case PetPersonalityBranch::Active:
      return adult ? (close ? "YOU'RE MY FAVORITE ADVENTURE PARTNER." : "I FOUND A NEW TRAIL FOR US.")
                   : (close ? "EVERY ADVENTURE IS BETTER WITH YOU." : "READY FOR OUR NEXT ADVENTURE?");
    default:
      return nullptr;
  }
}

// `random` is used twice: its remainder after 3 decides whether a youth or adult speaks in its personality's
// voice, and the rest of it picks from the pool, so the two choices do not correlate.
inline const char* petTalkLine(PetCoreState& pet, const uint32_t random) {
  const PetDialogueContext context = pet_dialogue_context_for_state(pet);
  if (context != PetDialogueContext::Idle) {
    const PetDialogueEntry* entry = pet_dialogue_pick(pet, context, random);
    return entry != nullptr ? entry->text : "I'M LISTENING.";
  }
  if (const char* own = petPersonalityTalk(pet); own != nullptr && random % 3U == 0U) return own;
  const PetDialogueEntry* entry = pet_dialogue_pick(pet, PetDialogueContext::Talk, random / 3U);
  return entry != nullptr ? entry->text : "I'M LISTENING.";
}

// nullptr when none applies, and the caller falls back to pet_dialogue_pick().
inline const char* petHomeLine(const PetCoreState& pet, const PetCoreProfile& profile, const uint32_t random) {
  if (petMustRest(pet)) return "TAP ME TO TUCK ME IN.";
  if (petIsLowOnEnergy(pet)) return "I'M LOW ON ENERGY. MAY I REST?";

  // At the growth limit but not growing up: its needs are below the care floor.
  if (pet.stage != PetLifeStage::Egg && pet.stage != PetLifeStage::Adult && pet.stage != PetLifeStage::Elder &&
      pet.growth >= pet_core_growth_limit(pet, profile) && !pet_core_can_evolve(pet, profile)) {
    switch (pet.stage) {
      case PetLifeStage::Hatchling:
        return "CARE FOR ME TO HELP ME GROW.";
      case PetLifeStage::Child:
        return "CARE FOR ME TO FIND MY PATH.";
      default:
        return "CARE FOR ME TO HELP ME GROW UP.";
    }
  }

  // Bunny shows these whatever the mood. Here a hungry, tired or sad rabbit keeps
  // saying so, because that is the line the owner can act on.
  if (pet_dialogue_context_for_state(pet) != PetDialogueContext::Idle) return nullptr;

  static constexpr const char* kYouth[3][3] = {
      {"I PACKED A SNACK FOR US.", "I CAN SMELL A CARROT NEARBY.", "SHALL WE TRY A NEW TREAT?"},
      {"I'M ALWAYS CLOSE BY.", "THIS FEELS LIKE HOME.", "I SAVED YOU A WARM HUG."},
      {"LET'S RACE TOGETHER!", "A NEW ADVENTURE AWAITS!", "I'M READY TO MOVE!"},
  };
  static constexpr const char* kAdult[3][3] = {
      {"I PERFECTED A RECIPE FOR US.", "GOOD FOOD MAKES A WARM HOME.", "I SAVED THE CRUNCHIEST CARROT."},
      {"WE GREW UP SIDE BY SIDE.", "MY HEART IS ALWAYS WITH YOU.", "THERE'S ALWAYS ROOM FOR A HUG."},
      {"I MAPPED A NEW TRAIL FOR US.", "BIG ADVENTURES START AT HOME.", "MY BACKPACK IS ALWAYS READY."},
  };
  if (pet.stage != PetLifeStage::Youth && pet.stage != PetLifeStage::Adult) return nullptr;
  int branch;
  switch (pet.branch) {
    case PetPersonalityBranch::Foodie:
      branch = 0;
      break;
    case PetPersonalityBranch::Affectionate:
      branch = 1;
      break;
    case PetPersonalityBranch::Active:
      branch = 2;
      break;
    default:
      return nullptr;
  }
  // A third of the time: the rest falls back to the general chatter, which is now a large pool.
  if (random % 3U != 0U) return nullptr;
  return (pet.stage == PetLifeStage::Youth ? kYouth : kAdult)[branch][(random / 3U) % 3U];
}

// The part of the day for a local hour 0 to 23 (Idle if the hour is unknown, which is negative).
inline PetDialogueContext petDayPart(const int hour) {
  if (hour < 0 || hour > 23) return PetDialogueContext::Idle;
  if (hour >= 5 && hour < 12) return PetDialogueContext::Morning;
  if (hour >= 12 && hour < 18) return PetDialogueContext::Afternoon;
  if (hour >= 18 && hour < 23) return PetDialogueContext::Evening;
  return PetDialogueContext::Night;
}

// The everyday bubble: idle chatter, and one time in four a line for the time of day if the hour is known.
inline const char* petIdleBubble(PetCoreState& pet, const int hour, const uint32_t random) {
  const PetDialogueContext part = petDayPart(hour);
  const bool byTime = part != PetDialogueContext::Idle && random % 4U == 0U;
  const PetDialogueEntry* entry = pet_dialogue_pick(pet, byTime ? part : PetDialogueContext::Idle, random / 4U);
  return entry != nullptr ? entry->text : nullptr;
}

// What it dreams while asleep.
inline const char* petDreamLine(PetCoreState& pet, const uint32_t random) {
  const PetDialogueEntry* entry = pet_dialogue_pick(pet, PetDialogueContext::Sleep, random);
  return entry != nullptr ? entry->text : nullptr;
}

// Coming home from an outing, in the voice of the souvenir it brings. A rabbit with no personality
// yet carries the default (active) souvenir, so it speaks as that.
inline const char* petHomecomingLine(PetCoreState& pet, const uint32_t random) {
  const PetPersonalityBranch as =
      pet.branch == PetPersonalityBranch::Undecided ? PetPersonalityBranch::Active : pet.branch;
  const PetDialogueEntry* entry = pet_dialogue_pick_as(pet, PetDialogueContext::Homecoming, random, as);
  return entry != nullptr ? entry->text : nullptr;
}
