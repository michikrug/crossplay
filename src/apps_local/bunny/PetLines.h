#pragma once

// The line the home screen prefers over the general chatter in PetDialogue: what
// the pet needs, why it is not growing yet, or, for a settled youth or adult, a
// line in the voice of its personality. The wording and order are Sticky Bunny's
// (MIT, https://github.com/limengdu/reTerminal_Sticky_Bunny). Freestanding.

#include <cstdint>

#include "PetCore.h"
#include "PetDialogue.h"
#include "PetLifecycle.h"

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
  return (pet.stage == PetLifeStage::Youth ? kYouth : kAdult)[branch][random % 3U];
}
