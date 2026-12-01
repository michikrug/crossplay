#pragma once

// Ported from Sticky Bunny's pet_idle_scheduler (MIT, https://github.com/limengdu/reTerminal_Sticky_Bunny).
// Freestanding and host-tested. Snake_case kept so a diff against upstream stays readable.

#include <cstdint>

#include "PetCore.h"

enum class PetIdleAction : uint8_t {
  None,
  Blink,
  EarTwitch,
  LookAround,
  Stretch,
  Hungry,
  Tired,
};

// Selects one state-aware idle action while avoiding the last two actions.
PetIdleAction pet_idle_select(const PetCoreState& state, PetIdleAction previous, PetIdleAction second_previous,
                              uint32_t random_value);

// Returns the dialogue shown while one idle action is visible.
const char* pet_idle_message(PetIdleAction action, PetLifeStage stage);

// Returns the delay before the next autonomous action.
uint32_t pet_idle_next_delay_ms(uint32_t random_value);

const char* pet_idle_action_name(PetIdleAction action);
