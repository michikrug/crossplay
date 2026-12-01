#include "PetOuting.h"

#include "PetSave.h"

namespace {

constexpr uint32_t kPackingHoldMs = 1500U;
constexpr uint32_t kLeavingHoldMs = 1800U;
constexpr uint32_t kReturningHoldMs = 1700U;
constexpr uint32_t kReunionHoldMs = 2300U;

constexpr uint32_t kSecondsPerDay = 86400U;
constexpr uint32_t kEarliestDepartureSecond = 9U * 3600U;
constexpr uint32_t kLatestDepartureSecond = 16U * 3600U;
constexpr uint32_t kDepartureLeadSeconds = 10U * 60U;
constexpr uint32_t kMinimumAwaySeconds = 3600U;
constexpr uint32_t kMaximumAwaySeconds = 25200U;
constexpr uint32_t kChanceNumerator = 2U;
constexpr uint32_t kChanceDenominator = 5U;

bool deadline_reached(const uint32_t now_ms, const uint32_t deadline_ms) {
  return static_cast<int32_t>(now_ms - deadline_ms) >= 0;
}

uint32_t inclusive_random(const uint32_t minimum, const uint32_t maximum, const uint32_t random_value) {
  return minimum + random_value % (maximum - minimum + 1U);
}

void put_u32(uint8_t* out, const uint32_t value) {
  for (int i = 0; i < 4; ++i) out[i] = static_cast<uint8_t>(value >> (8 * i));
}

uint32_t get_u32(const uint8_t* in) {
  uint32_t value = 0;
  for (int i = 0; i < 4; ++i) value |= static_cast<uint32_t>(in[i]) << (8 * i);
  return value;
}

}  // namespace

bool pet_outing_plan_day(PetOutingPlan& plan, const uint32_t now_epoch_seconds, const uint32_t decision_random,
                         const uint32_t departure_random, const uint32_t duration_random) {
  if (now_epoch_seconds == 0U) return false;

  const uint32_t day_key = now_epoch_seconds / kSecondsPerDay;
  if (plan.decision_day_key >= day_key) return false;

  plan.decision_day_key = day_key;
  plan.departure_epoch_seconds = 0U;
  plan.return_epoch_seconds = 0U;
  if (decision_random % kChanceDenominator >= kChanceNumerator) return true;

  const uint32_t day_start = day_key * kSecondsPerDay;
  uint32_t earliest = day_start + kEarliestDepartureSecond;
  if (now_epoch_seconds + kDepartureLeadSeconds > earliest) earliest = now_epoch_seconds + kDepartureLeadSeconds;
  const uint32_t latest = day_start + kLatestDepartureSecond;
  // Too late in the day to leave: it stays home, and the decision still counts for today.
  if (earliest > latest) return true;

  plan.departure_epoch_seconds = inclusive_random(earliest, latest, departure_random);
  plan.return_epoch_seconds =
      plan.departure_epoch_seconds + inclusive_random(kMinimumAwaySeconds, kMaximumAwaySeconds, duration_random);
  return true;
}

PetOutingPlanStatus pet_outing_plan_status(const PetOutingPlan& plan, const uint32_t now_epoch_seconds) {
  if (plan.decision_day_key == 0U) return PetOutingPlanStatus::Unplanned;
  if (plan.departure_epoch_seconds == 0U || plan.return_epoch_seconds == 0U) return PetOutingPlanStatus::StayingHome;
  if (now_epoch_seconds < plan.departure_epoch_seconds) return PetOutingPlanStatus::Scheduled;
  if (now_epoch_seconds < plan.return_epoch_seconds) return PetOutingPlanStatus::Away;
  return PetOutingPlanStatus::Completed;
}

uint32_t pet_outing_plan_remaining_seconds(const PetOutingPlan& plan, const uint32_t now_epoch_seconds) {
  return plan.return_epoch_seconds > now_epoch_seconds ? plan.return_epoch_seconds - now_epoch_seconds : 0U;
}

void pet_outing_complete_plan(PetOutingPlan& plan) {
  plan.departure_epoch_seconds = 0U;
  plan.return_epoch_seconds = 0U;
}

void pet_outing_sanitize_plan(PetOutingPlan& plan) {
  const bool empty = plan.departure_epoch_seconds == 0U && plan.return_epoch_seconds == 0U;
  const bool timed = plan.decision_day_key != 0U && plan.departure_epoch_seconds != 0U &&
                     plan.return_epoch_seconds > plan.departure_epoch_seconds;
  if (plan.decision_day_key == 0U || (!empty && !timed)) plan = {};
}

void pet_outing_plan_encode(const PetOutingPlan& plan, uint8_t (&out)[kPetOutingPlanBytes]) {
  out[0] = 'B';
  out[1] = 'O';
  put_u32(out + 4, plan.decision_day_key);
  put_u32(out + 8, plan.departure_epoch_seconds);
  put_u32(out + 12, plan.return_epoch_seconds);
  const uint16_t sum = pet_save_checksum(out + 4, 12);
  out[2] = static_cast<uint8_t>(sum);
  out[3] = static_cast<uint8_t>(sum >> 8);
}

bool pet_outing_plan_decode(const uint8_t (&in)[kPetOutingPlanBytes], PetOutingPlan& plan) {
  if (in[0] != 'B' || in[1] != 'O') return false;
  const uint16_t stored = static_cast<uint16_t>(in[2] | (in[3] << 8));
  if (stored != pet_save_checksum(in + 4, 12)) return false;
  PetOutingPlan read;
  read.decision_day_key = get_u32(in + 4);
  read.departure_epoch_seconds = get_u32(in + 8);
  read.return_epoch_seconds = get_u32(in + 12);
  pet_outing_sanitize_plan(read);
  plan = read;
  return true;
}

bool pet_outing_active(const PetOutingSession& session) { return session.phase != PetOutingPhase::Home; }

bool pet_outing_start(PetOutingSession& session, const uint32_t now_ms, const uint32_t away_duration_ms) {
  if (pet_outing_active(session) || away_duration_ms == 0U) return false;
  session.phase = PetOutingPhase::Packing;
  session.away_duration_ms = away_duration_ms;
  session.phase_deadline_ms = now_ms + kPackingHoldMs;
  return true;
}

bool pet_outing_resume_away(PetOutingSession& session, const uint32_t now_ms, const uint32_t remaining_ms) {
  if (pet_outing_active(session) || remaining_ms == 0U) return false;
  session.phase = PetOutingPhase::Away;
  session.away_duration_ms = remaining_ms;
  session.phase_deadline_ms = now_ms + remaining_ms;
  return true;
}

bool pet_outing_resume_returning(PetOutingSession& session, const uint32_t now_ms) {
  if (pet_outing_active(session)) return false;
  session.phase = PetOutingPhase::Returning;
  session.away_duration_ms = 0U;
  session.phase_deadline_ms = now_ms + kReturningHoldMs;
  return true;
}

bool pet_outing_update(PetOutingSession& session, const uint32_t now_ms) {
  if (session.phase == PetOutingPhase::Home || !deadline_reached(now_ms, session.phase_deadline_ms)) return false;
  switch (session.phase) {
    case PetOutingPhase::Packing:
      session.phase = PetOutingPhase::Leaving;
      session.phase_deadline_ms = now_ms + kLeavingHoldMs;
      break;
    case PetOutingPhase::Leaving:
      session.phase = PetOutingPhase::Away;
      session.phase_deadline_ms = now_ms + session.away_duration_ms;
      break;
    case PetOutingPhase::Away:
      session.phase = PetOutingPhase::Returning;
      session.phase_deadline_ms = now_ms + kReturningHoldMs;
      break;
    case PetOutingPhase::Returning:
      session.phase = PetOutingPhase::Reunion;
      session.phase_deadline_ms = now_ms + kReunionHoldMs;
      break;
    case PetOutingPhase::Reunion:
      session.phase = PetOutingPhase::Home;
      session.away_duration_ms = 0U;
      session.phase_deadline_ms = 0U;
      break;
    case PetOutingPhase::Home:
    default:
      return false;
  }
  return true;
}

bool pet_outing_call_home(PetOutingSession& session, const uint32_t now_ms) {
  if (session.phase != PetOutingPhase::Away) return false;
  session.phase = PetOutingPhase::Returning;
  session.phase_deadline_ms = now_ms + kReturningHoldMs;
  return true;
}
