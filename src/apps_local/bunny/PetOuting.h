#pragma once

// Outings, ported from Sticky Bunny's desktop_pet_outing (MIT,
// https://github.com/limengdu/reTerminal_Sticky_Bunny). Once per UTC day the rabbit
// may decide to go out for one to seven hours; the plan is a pair of epoch times, so
// it needs no wake-up, only a clock to compare. Freestanding and host-tested.
// Production balance only: Bunny's accelerated test timings are dropped.

#include <cstddef>
#include <cstdint>

struct PetOutingPlan {
  uint32_t decision_day_key = 0U;
  uint32_t departure_epoch_seconds = 0U;
  uint32_t return_epoch_seconds = 0U;
};

enum class PetOutingPlanStatus : uint8_t { Unplanned, StayingHome, Scheduled, Away, Completed };

enum class PetOutingPhase : uint8_t { Home, Packing, Leaving, Away, Returning, Reunion };

// The on-screen sequence. Times are millisecond deadlines compared with a signed
// difference, so the counter wrapping does not matter.
struct PetOutingSession {
  PetOutingPhase phase = PetOutingPhase::Home;
  uint32_t away_duration_ms = 0U;
  uint32_t phase_deadline_ms = 0U;
};

// Decides today's outing once per UTC day: a 2 in 5 chance, leaving between 09:00 and
// 16:00 UTC but at least ten minutes from now, gone one to seven hours. True when a
// decision was made (so the plan changed and wants saving).
bool pet_outing_plan_day(PetOutingPlan& plan, uint32_t now_epoch_seconds, uint32_t decision_random,
                         uint32_t departure_random, uint32_t duration_random);

PetOutingPlanStatus pet_outing_plan_status(const PetOutingPlan& plan, uint32_t now_epoch_seconds);
uint32_t pet_outing_plan_remaining_seconds(const PetOutingPlan& plan, uint32_t now_epoch_seconds);

// Keeps today's decision but clears the trip once it has been shown.
void pet_outing_complete_plan(PetOutingPlan& plan);

// Anything that is not an empty or a consistent timed plan becomes an empty plan.
void pet_outing_sanitize_plan(PetOutingPlan& plan);

constexpr size_t kPetOutingPlanBytes = 16;
// 'B', 'O', a checksum, then the three fields little-endian.
void pet_outing_plan_encode(const PetOutingPlan& plan, uint8_t (&out)[kPetOutingPlanBytes]);
bool pet_outing_plan_decode(const uint8_t (&in)[kPetOutingPlanBytes], PetOutingPlan& plan);

bool pet_outing_active(const PetOutingSession& session);
// Starts at packing; the away phase lasts `away_duration_ms`.
bool pet_outing_start(PetOutingSession& session, uint32_t now_ms, uint32_t away_duration_ms);
// Opening the app mid-trip: straight to away, for the time still left.
bool pet_outing_resume_away(PetOutingSession& session, uint32_t now_ms, uint32_t remaining_ms);
// Opening the app after the return: the homecoming plays once.
bool pet_outing_resume_returning(PetOutingSession& session, uint32_t now_ms);
// Moves one due phase on. True when the phase changed and the screen needs redrawing.
bool pet_outing_update(PetOutingSession& session, uint32_t now_ms);
// CALL HER HOME: only while away.
bool pet_outing_call_home(PetOutingSession& session, uint32_t now_ms);
