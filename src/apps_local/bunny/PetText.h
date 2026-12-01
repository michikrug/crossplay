#pragma once

// Words the home screen uses that come straight from Sticky Bunny (MIT,
// https://github.com/limengdu/reTerminal_Sticky_Bunny): the title for a stage and
// personality, and the greeting for the first visit on a new day. Freestanding.

#include <cstdint>

#include "PetCore.h"

// "HEART YOUTH", "ACTIVE ADULT", "CHILD". Affectionate reads as "HEART" in titles.
inline const char* petStageLabel(const PetCoreState& pet) {
  switch (pet.stage) {
    case PetLifeStage::Egg:
      return "EGG";
    case PetLifeStage::Hatchling:
      return "HATCHLING";
    case PetLifeStage::Child:
      return "CHILD";
    case PetLifeStage::Youth:
      switch (pet.branch) {
        case PetPersonalityBranch::Foodie:
          return "FOODIE YOUTH";
        case PetPersonalityBranch::Affectionate:
          return "HEART YOUTH";
        case PetPersonalityBranch::Active:
          return "ACTIVE YOUTH";
        default:
          return "YOUTH";
      }
    case PetLifeStage::Adult:
    case PetLifeStage::Elder:
    default:
      switch (pet.branch) {
        case PetPersonalityBranch::Foodie:
          return "FOODIE ADULT";
        case PetPersonalityBranch::Affectionate:
          return "HEART ADULT";
        case PetPersonalityBranch::Active:
          return "ACTIVE ADULT";
        default:
          return "ADULT";
      }
  }
}

// The three-frame growing-up scene: frame 0 the old form, 1 the new form as a silhouette,
// 2 revealed. `after` is the pet once it has grown, so its stage says which scene.
inline const char* petEvolutionTitle(const PetCoreState& after, const int frame) {
  const bool adult = after.stage == PetLifeStage::Adult;
  const bool youth = after.stage == PetLifeStage::Youth;
  if (frame <= 0)
    return adult ? "OUR JOURNEY SHAPED ME..." : youth ? "MY PERSONALITY IS BLOOMING..." : "SOMETHING IS HAPPENING...";
  if (frame == 1) return adult ? "GROWING INTO MYSELF..." : youth ? "FINDING MY PATH..." : "GROWING...";
  return adult ? "I'M ALL GROWN UP!" : youth ? "I FOUND MY PATH!" : "LOOK! I GREW!";
}

inline const char* petEvolutionCaption(const PetCoreState& after, const int frame) {
  const bool adult = after.stage == PetLifeStage::Adult;
  const bool youth = after.stage == PetLifeStage::Youth;
  if (frame <= 0)
    return adult   ? "EVERY MOMENT HELPED ME GROW."
           : youth ? "ALL OUR DAYS SHAPED WHO I AM."
                   : "A WARM LIGHT SURROUNDS ME.";
  if (frame == 1)
    return adult ? "ONE LAST BRIGHT MOMENT..." : youth ? "ONE MORE MOMENT..." : "MY EARS ARE GETTING LONGER!";
  if (adult) {
    switch (after.branch) {
      case PetPersonalityBranch::Foodie:
        return "THE FOODIE IN ME GREW STRONG!";
      case PetPersonalityBranch::Affectionate:
        return "MY HEART GREW WITH OUR BOND!";
      case PetPersonalityBranch::Active:
        return "I'M READY FOR BIG ADVENTURES!";
      default:
        return "OUR ADULT JOURNEY BEGINS!";
    }
  }
  if (youth) {
    switch (after.branch) {
      case PetPersonalityBranch::Foodie:
        return "MY FOODIE PATH BEGINS!";
      case PetPersonalityBranch::Affectionate:
        return "MY HEART PATH BEGINS!";
      case PetPersonalityBranch::Active:
        return "MY ACTIVE PATH BEGINS!";
      default:
        return "MY YOUTH PATH BEGINS!";
    }
  }
  return "WELCOME TO THE CHILD STAGE!";
}

struct PetDailyGreeting {
  bool visible = false;
  uint32_t absence_days = 0;
  const char* message = nullptr;
};

// The first time the app opens on a new calendar day, the rabbit says how long it has
// been. Day keys are UTC days; 0 means there was no earlier visit.
inline PetDailyGreeting petDailyGreeting(const uint32_t previousDayKey, const uint32_t currentDayKey) {
  if (previousDayKey == 0U || currentDayKey <= previousDayKey) return {};
  const uint32_t days = currentDayKey - previousDayKey;
  if (days == 1U) return {true, days, "GOOD MORNING! I'M GLAD YOU'RE HERE."};
  if (days <= 3U) return {true, days, "WELCOME BACK! I SAVED YOUR SPOT."};
  return {true, days, "YOU'RE BACK! LET'S TAKE TODAY GENTLY."};
}
