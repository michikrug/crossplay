#pragma once

// Ported from Sticky Bunny's pet_dialogue (MIT, https://github.com/limengdu/reTerminal_Sticky_Bunny),
// whose selector and first phrase set come from the MIT-licensed openclaw-tamagotchi DialogueBook.
// Freestanding and host-tested. Snake_case kept so a diff against upstream stays readable.

#include <cstddef>
#include <cstdint>

#include "PetCore.h"

enum class PetDialogueContext : uint8_t {
  Idle,
  Walk,
  Sleep,
  Hungry,
  Sad,
  Tired,
  Feed,
  Pet,
  Talk,
  Play,
  Clean,
  EvolutionReady,
  EvolutionComplete,
};

struct PetDialogueEntry {
  uint16_t id;
  PetDialogueContext context;
  PetLifeStage minimum_stage;
  PetLifeStage maximum_stage;
  uint8_t minimum_bond;
  uint8_t maximum_bond;
  const char* text;
};

// Chooses an eligible line and updates the five-entry recent history.
const PetDialogueEntry* pet_dialogue_pick(PetCoreState& state, PetDialogueContext context, uint32_t random_value);

// Derives the most relevant dialogue context from the current pet state.
PetDialogueContext pet_dialogue_context_for_state(const PetCoreState& state);

// Returns the immutable dialogue table and its number of entries.
const PetDialogueEntry* pet_dialogue_entries(size_t& count);
