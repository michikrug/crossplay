#pragma once

// Which art file shows the pet. Names match the *.bin files the converter writes
// to /.crosspoint/bunny/ (assets_local/bunny), so a pose that has no art cannot
// ship: host-tests/bunnypet checks every name this can return against that folder.
//
// Freestanding: no renderer, no SD card.

#include <cstdio>

#include "PetCore.h"

enum class PetPose : uint8_t { Idle, Feed, Pet, Play };

// Idle poses only; blink, ear twitch and the other animation frames come with the
// animation step.
enum class PetIdleFrame : uint8_t { Normal, Hungry, Tired };

// Hunger shows before tiredness, the order pet_core_mood uses.
inline PetIdleFrame petIdleFrameFor(const PetCoreState& pet) {
  const PetMood mood = pet_core_mood(pet);
  if (mood == PetMood::Hungry) return PetIdleFrame::Hungry;
  if (mood == PetMood::Tired) return PetIdleFrame::Tired;
  return PetIdleFrame::Normal;
}

// Base name of the pose's art, "_mask" appended for its cut-out. Hatchlings use
// bare names (idle, feed), children a "child_" prefix, youths and adults
// "<stage>_<personality>_<pose>" with one signature pose in place of idle frames.
inline void petArtName(const PetCoreState& pet, const PetPose pose, const PetIdleFrame frame, const bool mask,
                       char (&out)[40]) {
  const char* poseName = pose == PetPose::Feed   ? "feed"
                         : pose == PetPose::Pet  ? "pet"
                         : pose == PetPose::Play ? "play"
                                                 : "idle";
  const char* suffix = mask ? "_mask" : "";

  switch (pet.stage) {
    case PetLifeStage::Egg:
      snprintf(out, sizeof(out), "egg_intact%s", suffix);
      return;
    case PetLifeStage::Hatchling:
    case PetLifeStage::Child: {
      const char* prefix = pet.stage == PetLifeStage::Child ? "child_" : "";
      if (pose == PetPose::Idle) {
        const char* frameName = frame == PetIdleFrame::Hungry  ? "_hungry"
                                : frame == PetIdleFrame::Tired ? "_tired"
                                                               : "";
        snprintf(out, sizeof(out), "%sidle%s%s", prefix, frameName, suffix);
      } else {
        snprintf(out, sizeof(out), "%s%s%s", prefix, poseName, suffix);
      }
      return;
    }
    case PetLifeStage::Youth:
    case PetLifeStage::Adult:
    case PetLifeStage::Elder:
    default: {
      const char* stage = pet.stage == PetLifeStage::Youth ? "youth" : "adult";
      // An undecided branch cannot reach youth; foodie keeps a damaged save drawable.
      const char* branch = pet.branch == PetPersonalityBranch::Affectionate ? "affectionate"
                           : pet.branch == PetPersonalityBranch::Active     ? "active"
                                                                            : "foodie";
      // A hungry youth or adult shows the feeding pose, as Bunny does.
      const char* name = pose == PetPose::Idle && frame == PetIdleFrame::Hungry ? "feed" : poseName;
      snprintf(out, sizeof(out), "%s_%s_%s%s", stage, branch, name, suffix);
      return;
    }
  }
}

// The egg frame for `taps` taps so far (0, 1 or 2), or the open egg once hatched.
inline void petEggName(const uint8_t taps, const bool opened, const bool mask, char (&out)[40]) {
  const char* base = opened ? "egg_open" : taps >= 2 ? "egg_crack_two" : taps >= 1 ? "egg_crack_one" : "egg_intact";
  snprintf(out, sizeof(out), "%s%s", base, mask ? "_mask" : "");
}

// The nest it sits in, which cracks along with the egg.
inline const char* petEggNestName(const uint8_t taps, const bool opened) {
  return opened ? "egg_nest_hatched" : taps >= 2 ? "egg_nest_cracked" : taps >= 1 ? "egg_nest_chip" : "egg_nest_intact";
}
