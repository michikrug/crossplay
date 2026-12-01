// The pet core, its save record and the wall-clock adapter.
//
// What these pin down, because the app depends on each:
//  - care is paced: daily growth and bond caps, and a per-action reward limit;
//  - time only moves forward: a clock that jumps back, or one that was never set,
//    must not age or rewind the pet;
//  - the offline gap is bounded, so a month away costs 14 days, not a dead pet;
//  - a damaged save slot never loses the pet while the other slot is intact.

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "../../src/apps_local/ClockFloor.h"
#include "../../src/apps_local/bunny/PetArt.h"
#include "../../src/apps_local/bunny/PetCore.h"
#include "../../src/apps_local/bunny/PetDialogue.h"
#include "../../src/apps_local/bunny/PetIdle.h"
#include "../../src/apps_local/bunny/PetLifecycle.h"
#include "../../src/apps_local/bunny/PetLines.h"
#include "../../src/apps_local/bunny/PetOuting.h"
#include "../../src/apps_local/bunny/PetSave.h"
#include "../../src/apps_local/bunny/PetSettings.h"
#include "../../src/apps_local/bunny/PetSound.h"
#include "../../src/apps_local/bunny/PetText.h"
#include "../../src/apps_local/bunny/PetTime.h"
#include "../../src/apps_local/bunny/ToneSequencer.h"

namespace {

int checks = 0;
int failures = 0;

void check(const bool ok, const char* what) {
  ++checks;
  if (!ok) {
    ++failures;
    std::printf("  FAIL: %s\n", what);
  }
}

constexpr uint32_t kDay = 20000;  // an arbitrary care-day key

const PetCoreProfile& profile() { return pet_core_production_profile(); }

void testCareIsPaced() {
  PetCoreState s = {};
  const auto feed1 = pet_core_apply_action_for_day(s, PetCoreAction::Feed, profile(), kDay);
  check(feed1.growth_delta == 4 && feed1.bond_delta == 1, "the first feeding of the day pays 4 growth, 1 bond");
  const auto feed2 = pet_core_apply_action_for_day(s, PetCoreAction::Feed, profile(), kDay);
  check(feed2.growth_delta == 2, "the second pays 2");
  const auto feed3 = pet_core_apply_action_for_day(s, PetCoreAction::Feed, profile(), kDay);
  check(feed3.growth_delta == 0 && feed3.bond_delta == 0, "the third pays nothing: feeding is not a growth farm");
  check(s.needs.food == 100, "but it still fills the bowl, clamped at 100");

  PetCoreState t = {};
  pet_core_apply_action_for_day(t, PetCoreAction::Feed, profile(), kDay);  // 4
  pet_core_apply_action_for_day(t, PetCoreAction::Feed, profile(), kDay);  // 2
  pet_core_apply_action_for_day(t, PetCoreAction::Play, profile(), kDay);  // 3
  pet_core_apply_action_for_day(t, PetCoreAction::Pet, profile(), kDay);   // 1
  check(t.growth_earned_today == 10, "four kinds of care add up to the 10-growth daily cap");
  const auto more = pet_core_apply_action_for_day(t, PetCoreAction::Pet, profile(), kDay);
  check(more.growth_delta == 0, "nothing more is earned that day");
  check(t.bond_earned_today <= profile().daily_bond_limit, "bond stays under its own daily cap");
}

void testCareStreak() {
  PetCoreState s = {};
  pet_core_apply_action_for_day(s, PetCoreAction::Pet, profile(), kDay);
  pet_core_apply_action_for_day(s, PetCoreAction::Pet, profile(), kDay);
  check(s.care_streak == 1, "two actions on one day are one day of care");
  pet_core_apply_action_for_day(s, PetCoreAction::Pet, profile(), kDay + 1);
  check(s.care_streak == 2 && s.best_care_streak == 2, "the next day extends the streak");
  pet_core_apply_action_for_day(s, PetCoreAction::Pet, profile(), kDay + 3);
  check(s.care_streak == 1 && s.best_care_streak == 2, "a missed day restarts it, the best is kept");
}

void testPlayCostsEnergy() {
  PetCoreState s = {};
  pet_core_apply_action_for_day(s, PetCoreAction::Play, profile(), kDay);
  check(s.needs.energy == 72 && s.needs.joy == 92 && s.needs.food == 76, "play: +12 joy, -8 energy, -4 food");
}

void testRestToggles() {
  PetCoreState s = {};
  pet_core_apply_action_for_day(s, PetCoreAction::Rest, profile(), kDay);
  check(s.activity == PetActivity::Sleeping, "rest puts the pet to sleep");
  pet_core_apply_action_for_day(s, PetCoreAction::Rest, profile(), kDay);
  check(s.activity == PetActivity::Idle, "and again wakes it");

  PetCoreState a = {};
  a.needs.energy = 10;
  a.activity = PetActivity::Sleeping;
  pet_core_advance_minutes(a, 5, profile(), false);
  check(a.needs.energy == 40, "sleeping restores 6 energy a minute");
  PetCoreState b = {};
  b.needs.energy = 40;
  pet_core_advance_minutes(b, 5, profile(), false);
  check(b.needs.energy == 35, "awake costs 1 a minute");
}

void testOfflineTimeIsGentleAndBounded() {
  PetCoreState watched = {};
  pet_core_advance_minutes(watched, 100, profile(), false);
  check(watched.needs.food == 0, "watched minutes can empty the bowl");

  PetCoreState away = {};
  pet_core_advance_minutes(away, 100, profile(), true);
  check(away.needs.food == 15 && away.needs.joy >= 15, "an offline gap stops at the floor: 15");

  PetCoreState month = {};
  pet_core_advance_minutes(month, 31u * 24u * 60u, profile(), true);
  check(month.age_minutes == profile().maximum_offline_minutes, "a month away counts as 14 days");
}

void testCareMistake() {
  PetCoreState s = {};
  s.needs.energy = 5;
  pet_core_advance_minutes(s, 1, profile(), false);
  check(s.care_mistakes == 1 && s.bond == 17, "a need at rock bottom is a mistake and costs a point of bond");
  pet_core_advance_minutes(s, 30, profile(), false);
  check(s.care_mistakes == 1, "one an hour at most");
}

void testMood() {
  PetCoreState s = {};
  s.needs.food = 30;
  check(pet_core_mood(s) == PetMood::Hungry, "hunger outranks everything");
  s.needs.food = 80;
  s.needs.energy = 35;
  check(pet_core_mood(s) == PetMood::Tired, "then tiredness");
  s.activity = PetActivity::Sleeping;
  check(pet_core_mood(s) != PetMood::Tired, "a sleeping pet is not tired");
  s.activity = PetActivity::Idle;
  s.needs.energy = 80;
  s.needs.joy = 90;
  check(pet_core_mood(s) == PetMood::Ecstatic, "joy 90 is ecstatic");
  s.needs.joy = 14;
  check(pet_core_mood(s) == PetMood::Miserable, "joy under 15 is miserable");
}

void testEvolution() {
  PetCoreState s = {};
  check(!pet_core_can_evolve(s, profile()), "a fresh hatchling has not grown enough");
  s.growth = profile().hatchling_growth_limit;
  check(pet_core_can_evolve(s, profile()), "at the growth limit, with its needs met, it can");
  s.needs.food = 39;
  check(!pet_core_can_evolve(s, profile()), "but not while a need is below 40");
  s.needs.food = 80;
  check(pet_core_evolve(s, profile()) && s.stage == PetLifeStage::Child, "hatchling -> child");
  check(s.activity == PetActivity::Evolving && !s.evolution_ready, "the evolution animation state is set");

  s.growth = profile().child_growth_limit;
  check(!pet_core_evolve(s, profile()), "a child cannot become a youth before it has a personality");
  pet_core_choose_personality(s, PetPersonalityBranch::Foodie);
  check(pet_core_evolve(s, profile()) && s.stage == PetLifeStage::Youth, "with one, it can");

  s.growth = profile().youth_growth_limit;
  check(pet_core_evolve(s, profile()) && s.stage == PetLifeStage::Adult, "youth -> adult");
  check(!pet_core_can_evolve(s, profile()), "adults do not evolve");

  PetCoreState egg = {};
  egg.stage = PetLifeStage::Egg;
  check(!pet_core_can_evolve(egg, profile()), "an egg hatches by taps, not growth");
}

void testPersonality() {
  PetCoreState s = {};
  s.foodie_score = 10;
  s.affectionate_score = 4;
  auto d = pet_core_personality_decision(s);
  check(!d.choice_required && d.automatic_branch == PetPersonalityBranch::Foodie, "a six-point lead decides");
  s.foodie_score = 9;
  d = pet_core_personality_decision(s);
  check(d.choice_required, "five points is a tie the owner breaks");
  check(pet_core_choose_personality(s, PetPersonalityBranch::Active), "the owner picks");
  check(!pet_core_choose_personality(s, PetPersonalityBranch::Foodie), "and it cannot be changed");
  PetCoreState u = {};
  check(!pet_core_choose_personality(u, PetPersonalityBranch::Undecided), "undecided is not a choice");
}

void testEnvironmentAdvancesByDifference() {
  PetCoreState s = {};
  PetEnvironmentSnapshot env = {};
  env.rtc_valid = true;
  env.rtc_epoch_seconds = 1'800'000'000;
  pet_core_apply_environment(s, env, profile());
  check(s.age_minutes == 0 && s.last_rtc_epoch_seconds == env.rtc_epoch_seconds,
        "the first reading only stamps the time");
  check(s.current_day_key == env.rtc_epoch_seconds / 86400, "and the care day");

  env.rtc_epoch_seconds += 60 * 10 + 30;
  env.elapsed_time_is_offline = true;
  pet_core_apply_environment(s, env, profile());
  check(s.age_minutes == 10, "ten whole minutes passed; the odd 30 seconds do not count yet");

  const uint32_t before = s.last_rtc_epoch_seconds;
  const uint32_t age = s.age_minutes;
  env.rtc_epoch_seconds -= 5000;
  pet_core_apply_environment(s, env, profile());
  check(s.age_minutes == age && s.last_rtc_epoch_seconds == before, "a clock that jumps back changes nothing");

  PetEnvironmentSnapshot unset = {};
  pet_core_apply_environment(s, unset, profile());
  check(s.age_minutes == age && s.last_rtc_epoch_seconds == before, "an invalid reading changes nothing");

  PetCoreState nextDay = s;
  env.rtc_epoch_seconds = before + 86400;
  pet_core_apply_environment(nextDay, env, profile());
  check(nextDay.day == s.day + 1 && nextDay.growth_earned_today == 0, "a new calendar day resets the daily counters");

  PetCoreState egg = {};
  egg.stage = PetLifeStage::Egg;
  env.rtc_epoch_seconds = 1'800'000'000;
  pet_core_apply_environment(egg, env, profile());
  env.rtc_epoch_seconds += 36000;
  pet_core_apply_environment(egg, env, profile());
  check(egg.age_minutes == 0 && egg.needs.food == 80, "an egg does not age");
}

void testSanitize() {
  PetCoreState s = {};
  s.needs.food = 250;
  s.bond = 200;
  s.day = 0;
  s.branch = static_cast<PetPersonalityBranch>(9);
  s.activity = PetActivity::Reserved;
  pet_core_sanitize(s, profile());
  check(s.needs.food == 100 && s.bond == 100 && s.day == 1, "out-of-range fields are clamped");
  check(s.branch == PetPersonalityBranch::Undecided && s.activity == PetActivity::Idle, "and bad enums reset");
}

PetSaveRecord recordAt(const uint32_t sequence, const uint16_t growth) {
  PetCoreState s = {};
  s.growth = growth;
  return pet_save_make_record(s, sequence, 1'800'000'000);
}

void testSaveRecord() {
  const PetSaveRecord r = recordAt(5, 77);
  check(pet_save_validate(r), "a fresh record validates");

  PetSaveRecord bad = r;
  bad.state.growth ^= 1;
  check(!pet_save_validate(bad), "a flipped bit in the state fails the checksum");
  bad = r;
  bad.magic = 0;
  check(!pet_save_validate(bad), "no magic, no pet");
  bad = r;
  bad.format_version++;
  check(!pet_save_validate(bad), "a different format version is refused");
  bad = r;
  bad.state_size++;
  check(!pet_save_validate(bad), "a different state size is refused");
  bad = r;
  bad.state.version++;
  bad.checksum = pet_save_checksum(reinterpret_cast<const uint8_t*>(&bad.state), sizeof(bad.state));
  check(!pet_save_validate(bad), "a state from another core version is refused even with a good checksum");
}

void testSlotSelection() {
  PetSaveRecord slots[2] = {recordAt(4, 10), recordAt(5, 20)};
  check(pet_save_select_newest(slots, 2) == 1, "the higher sequence is newest");
  check(pet_save_select_write_slot(slots, 2) == 0, "and the older slot is overwritten next");

  slots[1].state.growth ^= 1;  // the newest is damaged
  check(pet_save_select_newest(slots, 2) == 0, "a damaged newest slot falls back to the other");
  check(pet_save_select_write_slot(slots, 2) == 1, "and the damaged one is the next to be rewritten");

  slots[0].magic = 0;
  check(pet_save_select_newest(slots, 2) == -1, "no valid slot reports none");

  PetSaveRecord wrap[2] = {recordAt(0xFFFFFFFFu, 1), recordAt(1, 2)};
  check(pet_save_select_newest(wrap, 2) == 1, "sequence 1 follows 0xFFFFFFFF");
}

void testWallClockAdapter() {
  const int64_t built = clockfloor::epochOfBuildDate(__DATE__);
  const auto good = petEnvironment(built + 3600, true);
  check(good.rtc_valid && good.rtc_epoch_seconds == built + 3600 && good.elapsed_time_is_offline,
        "a plausible time passes through");
  check(!petEnvironment(1770379200, true).rtc_valid, "the Sticky's never-set February is not today");
  check(!petEnvironment(0, true).rtc_valid, "epoch zero is not a time");
  check(!petEnvironment(INT64_C(0x100000000), true).rtc_valid, "past 2106 does not fit the core's 32 bits");
}

bool artExists(const char* name) {
  // run.sh cd's here, so the converter's output folder is two levels up.
  const std::string path = std::string("../../assets_local/bunny/") + name + ".bin";
  FILE* f = std::fopen(path.c_str(), "rb");
  if (f != nullptr) std::fclose(f);
  return f != nullptr;
}

void testEveryPoseHasArt() {
  const PetLifeStage stages[] = {PetLifeStage::Hatchling, PetLifeStage::Child, PetLifeStage::Youth,
                                 PetLifeStage::Adult};
  const PetPersonalityBranch branches[] = {PetPersonalityBranch::Foodie, PetPersonalityBranch::Affectionate,
                                           PetPersonalityBranch::Active, PetPersonalityBranch::Undecided};
  const PetPose poses[] = {PetPose::Idle, PetPose::Feed, PetPose::Pet, PetPose::Play};
  const PetIdleFrame frames[] = {PetIdleFrame::Normal, PetIdleFrame::Hungry,    PetIdleFrame::Tired,
                                 PetIdleFrame::Blink,  PetIdleFrame::EarTwitch, PetIdleFrame::LookAround,
                                 PetIdleFrame::Stretch};
  int missing = 0;
  int total = 0;
  for (const auto stage : stages) {
    for (const auto branch : branches) {
      for (const auto pose : poses) {
        for (const auto frame : frames) {
          for (const bool mask : {false, true}) {
            PetCoreState s = {};
            s.stage = stage;
            s.branch = branch;
            char name[40];
            petArtName(s, pose, frame, mask, name);
            ++total;
            if (!artExists(name)) {
              ++missing;
              std::printf("  no art for %s\n", name);
            }
          }
        }
      }
    }
  }
  check(missing == 0 && total > 0, "every stage, personality, pose and frame names a file that exists");

  PetCoreState egg = {};
  egg.stage = PetLifeStage::Egg;
  char name[40];
  petArtName(egg, PetPose::Idle, PetIdleFrame::Normal, true, name);
  check(artExists(name), "and so does the egg");
}

void testArtNames() {
  char name[40];
  PetCoreState s = {};
  petArtName(s, PetPose::Idle, PetIdleFrame::Normal, false, name);
  check(std::strcmp(name, "idle") == 0, "a hatchling idles as 'idle'");
  petArtName(s, PetPose::Idle, PetIdleFrame::Tired, true, name);
  check(std::strcmp(name, "idle_tired_mask") == 0, "tired, cut out");
  petArtName(s, PetPose::Idle, PetIdleFrame::EarTwitch, false, name);
  check(std::strcmp(name, "idle_ear_twitch") == 0, "a hatchling's ear twitch");
  s.stage = PetLifeStage::Child;
  petArtName(s, PetPose::Idle, PetIdleFrame::LookAround, false, name);
  check(std::strcmp(name, "child_idle_look_around") == 0, "a child's look around");
  s.stage = PetLifeStage::Youth;
  s.branch = PetPersonalityBranch::Affectionate;
  petArtName(s, PetPose::Idle, PetIdleFrame::Blink, false, name);
  check(std::strcmp(name, "youth_affectionate_signature") == 0, "a youth has one signature pose for every action");
  s.stage = PetLifeStage::Hatchling;
  s.stage = PetLifeStage::Child;
  petArtName(s, PetPose::Feed, PetIdleFrame::Normal, false, name);
  check(std::strcmp(name, "child_feed") == 0, "a child feeds as child_feed");
  s.stage = PetLifeStage::Adult;
  s.branch = PetPersonalityBranch::Active;
  petArtName(s, PetPose::Idle, PetIdleFrame::Hungry, false, name);
  check(std::strcmp(name, "adult_active_feed") == 0, "a hungry adult shows its feeding pose");
}

void testIdleFrameFollowsMood() {
  PetCoreState s = {};
  check(petIdleFrameFor(s) == PetIdleFrame::Normal, "a content pet idles normally");
  s.needs.energy = 20;
  check(petIdleFrameFor(s) == PetIdleFrame::Tired, "low energy looks tired");
  s.needs.food = 20;
  check(petIdleFrameFor(s) == PetIdleFrame::Hungry, "hunger shows before tiredness");
}

void testGrowthLimit() {
  PetCoreState s = {};
  check(pet_core_growth_limit(s, profile()) == profile().hatchling_growth_limit, "a hatchling grows to 30");
  s.stage = PetLifeStage::Child;
  check(pet_core_growth_limit(s, profile()) == profile().child_growth_limit, "a child to 120");
  s.stage = PetLifeStage::Adult;
  s.growth = 280;
  check(pet_core_growth_limit(s, profile()) == 280, "an adult has no further limit");
}

void testEggHatches() {
  PetCoreState egg = petNewEgg();
  check(egg.stage == PetLifeStage::Egg, "a new pet is an egg");

  PetEnvironmentSnapshot env = {};
  env.rtc_valid = true;
  env.rtc_epoch_seconds = 1'800'000'000;
  pet_core_apply_environment(egg, env, profile());
  petHatch(egg);
  check(egg.stage == PetLifeStage::Hatchling && egg.growth == 10 && egg.bond == 18,
        "it hatches into a fresh hatchling");
  check(egg.last_rtc_epoch_seconds == env.rtc_epoch_seconds && egg.current_day_key == env.rtc_epoch_seconds / 86400,
        "keeping the clock stamps");
  env.rtc_epoch_seconds += 600;
  pet_core_apply_environment(egg, env, profile());
  check(egg.age_minutes == 10, "so the next catch-up measures from the hatch, not from zero");
}

void testEggArtExists() {
  int missing = 0;
  for (uint8_t taps = 0; taps < 3; ++taps) {
    for (const bool opened : {false, true}) {
      for (const bool mask : {false, true}) {
        char name[40];
        petEggName(taps, opened, mask, name);
        if (!artExists(name)) {
          ++missing;
          std::printf("  no art for %s\n", name);
        }
      }
      if (!artExists(petEggNestName(taps, opened))) {
        ++missing;
        std::printf("  no nest art for %u/%d\n", taps, opened);
      }
    }
  }
  check(missing == 0, "every egg frame and nest exists");
}

void testLifecycleStep() {
  PetCoreState s = {};
  check(petLifecycleStep(s, profile()) == PetStep::None, "a hatchling below its limit has nothing due");

  s.growth = profile().hatchling_growth_limit;
  check(petLifecycleStep(s, profile()) == PetStep::Evolve && s.evolution_ready, "at its limit, it grows up");
  s.needs.joy = 10;
  check(petLifecycleStep(s, profile()) == PetStep::None && !s.evolution_ready, "unless a need is neglected");

  PetCoreState child = {};
  child.stage = PetLifeStage::Child;
  child.growth = profile().child_growth_limit;
  child.foodie_score = 12;
  check(petLifecycleStep(child, profile()) == PetStep::Evolve && child.branch == PetPersonalityBranch::Foodie,
        "a child with a clear favourite takes it and evolves");

  PetCoreState tie = {};
  tie.stage = PetLifeStage::Child;
  tie.growth = profile().child_growth_limit;
  tie.foodie_score = 5;
  tie.active_score = 4;
  check(petLifecycleStep(tie, profile()) == PetStep::ChoosePersonality && tie.branch == PetPersonalityBranch::Undecided,
        "a near-tie asks the owner");
  pet_core_choose_personality(tie, PetPersonalityBranch::Active);
  check(petLifecycleStep(tie, profile()) == PetStep::Evolve, "and once they choose, it evolves");

  PetCoreState young = {};
  young.stage = PetLifeStage::Child;
  young.growth = profile().child_growth_limit - 1;
  young.foodie_score = 12;
  check(petLifecycleStep(young, profile()) == PetStep::None && young.branch == PetPersonalityBranch::Undecided,
        "no personality is decided before the growth limit");

  PetCoreState adult = {};
  adult.stage = PetLifeStage::Adult;
  check(petLifecycleStep(adult, profile()) == PetStep::None, "an adult has nothing more to become");
}

void testDialogueTable() {
  size_t count = 0;
  const PetDialogueEntry* entries = pet_dialogue_entries(count);
  std::set<uint16_t> ids;
  size_t longest = 0;
  for (size_t i = 0; i < count; ++i) {
    ids.insert(entries[i].id);
    longest = std::max(longest, std::strlen(entries[i].text));
  }
  check(count > 0 && ids.size() == count, "every line has its own id, which the recent-history relies on");
  // The bubble holds two lines of about 20 characters.
  check(longest <= 32, "no line is too long for the speech bubble");
}

void testDialoguePick() {
  const PetDialogueContext contexts[] = {PetDialogueContext::Idle,
                                         PetDialogueContext::Hungry,
                                         PetDialogueContext::Sad,
                                         PetDialogueContext::Tired,
                                         PetDialogueContext::Feed,
                                         PetDialogueContext::Pet,
                                         PetDialogueContext::Play,
                                         PetDialogueContext::Sleep,
                                         PetDialogueContext::Talk,
                                         PetDialogueContext::EvolutionReady,
                                         PetDialogueContext::EvolutionComplete};
  const PetLifeStage stages[] = {PetLifeStage::Hatchling, PetLifeStage::Child, PetLifeStage::Youth,
                                 PetLifeStage::Adult};
  bool always = true;
  for (const auto stage : stages) {
    for (const auto context : contexts) {
      PetCoreState s = {};
      s.stage = stage;
      always = always && pet_dialogue_pick(s, context, 7) != nullptr;
    }
  }
  check(always, "every stage has something to say in every situation");

  PetCoreState s = {};
  const PetDialogueEntry* feed = pet_dialogue_pick(s, PetDialogueContext::Feed, 0);
  check(feed != nullptr && feed->context == PetDialogueContext::Feed, "feeding is answered with a feeding line");

  PetCoreState child = {};
  child.stage = PetLifeStage::Child;
  child.bond = 80;
  const PetDialogueEntry* talk = pet_dialogue_pick(child, PetDialogueContext::Talk, 3);
  check(talk != nullptr && child.bond >= talk->minimum_bond && child.bond <= talk->maximum_bond &&
            child.stage >= talk->minimum_stage && child.stage <= talk->maximum_stage,
        "a line is only used at a bond and stage it was written for");

  PetCoreState quiet = {};
  std::set<uint16_t> seen;
  for (uint32_t i = 0; i < 5; ++i) seen.insert(pet_dialogue_pick(quiet, PetDialogueContext::Idle, 0)->id);
  check(seen.size() == 5,
        "the same roll five times still gives five different lines: no repeats until the history is used up");
}

void testDialogueContext() {
  PetCoreState s = {};
  check(pet_dialogue_context_for_state(s) == PetDialogueContext::Idle, "a content pet chatters idly");
  s.needs.food = 10;
  check(pet_dialogue_context_for_state(s) == PetDialogueContext::Hungry, "a hungry one asks for food");
  s.needs.food = 80;
  s.needs.energy = 20;
  check(pet_dialogue_context_for_state(s) == PetDialogueContext::Tired, "a tired one says so");
  s.needs.energy = 80;
  s.needs.joy = 20;
  check(pet_dialogue_context_for_state(s) == PetDialogueContext::Sad, "an unhappy one is sad");
  s.needs.joy = 80;
  s.activity = PetActivity::Sleeping;
  check(pet_dialogue_context_for_state(s) == PetDialogueContext::Sleep, "and a sleeping one dreams");
}

void testSleep() {
  PetCoreState s = {};
  s.needs.energy = 0;
  check(petMustRest(s), "no energy at all means it must rest");
  s.needs.energy = 5;
  check(!petMustRest(s) && petIsLowOnEnergy(s), "a little left is low, not forced");
  s.needs.energy = 50;
  check(!petIsLowOnEnergy(s), "half is fine");

  s.needs.energy = 0;
  pet_core_apply_action_for_day(s, PetCoreAction::Rest, profile(), kDay);
  check(s.activity == PetActivity::Sleeping && !petMustRest(s), "resting puts it to bed");

  pet_core_advance_minutes(s, 10, profile(), false);
  check(s.needs.energy == 60 && !petWakeIfRested(s), "ten minutes of sleep give 60 energy and it stays asleep");
  pet_core_advance_minutes(s, 7, profile(), false);
  check(s.needs.energy == 100 && petWakeIfRested(s) && s.activity == PetActivity::Idle, "full energy wakes it up");
  check(!petWakeIfRested(s), "and only once");

  PetCoreState egg = petNewEgg();
  egg.needs.energy = 0;
  check(!petMustRest(egg) && !petIsLowOnEnergy(egg), "an egg never needs to rest");

  // Closing the app asleep and reopening it hours later: the gap restores energy.
  PetCoreState away = {};
  away.needs.energy = 20;
  away.activity = PetActivity::Sleeping;
  pet_core_advance_minutes(away, 4 * 60, profile(), true);
  check(away.needs.energy == 100 && petWakeIfRested(away), "an offline sleep is counted, and ends rested");
}

void testIdleScheduler() {
  PetCoreState s = {};
  // A content pet only does the four ordinary things, never the urgent ones.
  bool onlyCommon = true;
  for (uint32_t r = 0; r < 40; ++r) {
    const PetIdleAction a = pet_idle_select(s, PetIdleAction::None, PetIdleAction::None, r);
    onlyCommon = onlyCommon && a != PetIdleAction::Hungry && a != PetIdleAction::Tired && a != PetIdleAction::None;
  }
  check(onlyCommon, "a content pet blinks, twitches, looks around or stretches");

  PetCoreState hungry = {};
  hungry.needs.food = 10;
  int urgent = 0;
  for (uint32_t r = 0; r < 30; ++r) {
    if (pet_idle_select(hungry, PetIdleAction::None, PetIdleAction::None, r) == PetIdleAction::Hungry) ++urgent;
  }
  check(urgent >= 15, "a hungry pet shows it most of the time");
  check(pet_idle_select(hungry, PetIdleAction::Hungry, PetIdleAction::None, 1) != PetIdleAction::Hungry,
        "but not twice in a row");

  bool varied = true;
  for (uint32_t r = 0; r < 40; ++r) {
    const PetIdleAction a = pet_idle_select(s, PetIdleAction::Blink, PetIdleAction::Stretch, r);
    varied = varied && a != PetIdleAction::Blink && a != PetIdleAction::Stretch;
  }
  check(varied, "the last two actions are not repeated");

  uint32_t lo = 0xFFFFFFFFu;
  uint32_t hi = 0;
  for (uint32_t r = 0; r < 20000; r += 7) {
    const uint32_t d = pet_idle_next_delay_ms(r);
    lo = std::min(lo, d);
    hi = std::max(hi, d);
  }
  check(lo >= 12000 && hi <= 28000, "the next action comes 12 to 28 seconds later");

  size_t longest = 0;
  const PetLifeStage stages[] = {PetLifeStage::Hatchling, PetLifeStage::Child, PetLifeStage::Youth,
                                 PetLifeStage::Adult};
  const PetIdleAction actions[] = {PetIdleAction::None,       PetIdleAction::Blink,   PetIdleAction::EarTwitch,
                                   PetIdleAction::LookAround, PetIdleAction::Stretch, PetIdleAction::Hungry,
                                   PetIdleAction::Tired};
  for (const auto stage : stages) {
    for (const auto action : actions) longest = std::max(longest, std::strlen(pet_idle_message(action, stage)));
  }
  check(longest <= 40, "every idle line fits the speech bubble");
}

std::vector<std::string> g_log;
uint32_t g_clock = 0;
void fakeStart(const uint32_t hz) { g_log.push_back("on " + std::to_string(hz) + "@" + std::to_string(g_clock)); }
void fakeStop() { g_log.push_back("off@" + std::to_string(g_clock)); }

void testToneSequencer() {
  static const ToneNote notes[] = {{440, 100, 50}, {880, 100, 0}};
  ToneSequencer seq(fakeStart, fakeStop);
  g_log.clear();
  g_clock = 1000;
  seq.play(notes, 2, g_clock);
  check(seq.playing() && g_log.size() == 1 && g_log[0] == "on 440@1000", "the first note starts at once");

  g_clock = 1099;
  seq.update(g_clock);
  check(g_log.size() == 1, "and runs for its full 100ms");
  g_clock = 1100;
  seq.update(g_clock);
  check(g_log.size() == 2 && g_log[1] == "off@1100", "then goes quiet for its gap");
  g_clock = 1149;
  seq.update(g_clock);
  check(g_log.size() == 2, "without starting early");
  g_clock = 1150;
  seq.update(g_clock);
  check(g_log.size() == 3 && g_log[2] == "on 880@1150", "the next note follows the gap");
  g_clock = 1250;
  seq.update(g_clock);
  check(!seq.playing() && g_log.back() == "off@1250", "the last note ends it, with no gap");

  g_log.clear();
  g_clock = 5;
  seq.play(notes, 2, g_clock);
  seq.stop();
  check(!seq.playing() && g_log.back() == "off@5", "stop silences a note in progress");
  seq.stop();
  check(g_log.size() == 2, "and stopping twice does nothing more");

  // The millisecond counter wraps around about every 49 days.
  g_log.clear();
  g_clock = 0xFFFFFFC0u;
  seq.play(notes, 2, g_clock);
  g_clock = 0x30;
  seq.update(g_clock);
  check(g_log.size() == 2, "a note that spans the wrap still ends on time");
}

void testSettingsCodec() {
  BunnySettings s;
  check(!s.sound && s.animation, "sound starts off and animation on");
  uint8_t bytes[kBunnySettingsBytes];
  s.sound = true;
  s.animation = false;
  bunnySettingsEncode(s, bytes);
  BunnySettings back;
  check(bunnySettingsDecode(bytes, back) && back.sound && !back.animation, "settings survive a round trip");

  uint8_t junk[kBunnySettingsBytes] = {'X', 'S', 1, 1};
  BunnySettings keep;
  check(!bunnySettingsDecode(junk, keep) && !keep.sound && keep.animation,
        "a foreign file is refused and the defaults stay");
  uint8_t odd[kBunnySettingsBytes] = {'B', 'S', 2, 0};
  check(!bunnySettingsDecode(odd, keep), "so is a byte that is not a switch");
}

bool oneOf(const char* line, std::initializer_list<const char*> options) {
  if (line == nullptr) return false;
  for (const char* o : options) {
    if (std::strcmp(line, o) == 0) return true;
  }
  return false;
}

void testHomeLines() {
  PetCoreState s = {};
  check(petHomeLine(s, profile(), 0) == nullptr, "a content hatchling has no special line: the chatter takes over");

  s.needs.energy = 0;
  check(std::strcmp(petHomeLine(s, profile(), 0), "TAP ME TO TUCK ME IN.") == 0, "no energy: asks to be tucked in");
  s.needs.energy = 5;
  check(std::strcmp(petHomeLine(s, profile(), 0), "I'M LOW ON ENERGY. MAY I REST?") == 0, "nearly none: asks to rest");
  s.needs.energy = 80;

  s.growth = profile().hatchling_growth_limit;
  s.needs.joy = 20;
  check(std::strcmp(petHomeLine(s, profile(), 0), "CARE FOR ME TO HELP ME GROW.") == 0,
        "full of growth but neglected: says what it needs");
  s.needs.joy = 80;
  check(petHomeLine(s, profile(), 0) == nullptr, "and says nothing special once it can evolve");

  PetCoreState child = {};
  child.stage = PetLifeStage::Child;
  child.growth = profile().child_growth_limit;
  child.needs.food = 10;
  check(std::strcmp(petHomeLine(child, profile(), 0), "CARE FOR ME TO FIND MY PATH.") == 0,
        "a neglected child at its limit");

  const PetPersonalityBranch branches[] = {PetPersonalityBranch::Foodie, PetPersonalityBranch::Affectionate,
                                           PetPersonalityBranch::Active};
  bool all = true;
  for (const auto stage : {PetLifeStage::Youth, PetLifeStage::Adult}) {
    for (const auto branch : branches) {
      for (uint32_t r = 0; r < 9; r += 3) {  // a third of the rolls speak in character
        PetCoreState p = {};
        p.stage = stage;
        p.branch = branch;
        const char* line = petHomeLine(p, profile(), r);
        all = all && line != nullptr && std::strlen(line) <= 32;
      }
    }
  }
  check(all, "every youth and adult personality has its lines, and they fit the bubble");

  PetCoreState a = {};
  a.stage = PetLifeStage::Adult;
  a.branch = PetPersonalityBranch::Affectionate;
  check(petHomeLine(a, profile(), 1) == nullptr && petHomeLine(a, profile(), 2) == nullptr,
        "the other two rolls leave it to the everyday chatter");
  check(oneOf(petHomeLine(a, profile(), 3),
              {"WE GREW UP SIDE BY SIDE.", "MY HEART IS ALWAYS WITH YOU.", "THERE'S ALWAYS ROOM FOR A HUG."}),
        "an affectionate adult speaks affectionately");
  a.needs.food = 10;
  check(petHomeLine(a, profile(), 4) == nullptr, "but a hungry one falls back to asking for food");

  PetCoreState y = {};
  y.stage = PetLifeStage::Youth;
  check(petHomeLine(y, profile(), 0) == nullptr, "an undecided youth has no personality line");
  y.stage = PetLifeStage::Adult;
  y.growth = 999;
  check(petHomeLine(y, profile(), 0) == nullptr, "and an adult has no growth hint");
}

bool lineIsInContext(const char* text, const PetDialogueContext context) {
  size_t count = 0;
  const PetDialogueEntry* entries = pet_dialogue_entries(count);
  for (size_t i = 0; i < count; ++i) {
    if (entries[i].context == context && std::strcmp(entries[i].text, text) == 0) return true;
  }
  return false;
}

void testTalkLine() {
  PetCoreState hungry = {};
  hungry.needs.food = 10;
  const char* need = petTalkLine(hungry, 3);
  check(lineIsInContext(need, PetDialogueContext::Hungry), "a hungry rabbit answers with a need first");

  PetCoreState youth = {};
  youth.stage = PetLifeStage::Youth;
  youth.branch = PetPersonalityBranch::Foodie;
  youth.bond = 50;
  check(std::strcmp(petTalkLine(youth, 0), "WANT TO SHARE A SNACK?") == 0, "a youth speaks in its personality's voice");
  youth.bond = 70;
  check(std::strcmp(petTalkLine(youth, 0), "I SAVED MY FAVORITE SNACK FOR YOU.") == 0, "a closer one from love 70");

  PetCoreState adult = {};
  adult.stage = PetLifeStage::Adult;
  adult.branch = PetPersonalityBranch::Active;
  adult.bond = 69;
  check(std::strcmp(petTalkLine(adult, 0), "I FOUND A NEW TRAIL FOR US.") == 0,
        "an adult just under the close threshold");
  adult.bond = 100;
  check(std::strcmp(petTalkLine(adult, 0), "YOU'RE MY FAVORITE ADVENTURE PARTNER.") == 0, "and one at full love");

  PetCoreState hatchling = {};
  hatchling.bond = 20;
  const char* chat = petTalkLine(hatchling, 1);
  check(lineIsInContext(chat, PetDialogueContext::Talk), "a hatchling chats from the talking lines");

  PetCoreState undecided = {};
  undecided.stage = PetLifeStage::Youth;
  check(petTalkLine(undecided, 0) != nullptr, "an undecided youth still has something to say");

  bool fits = true;
  for (const auto stage : {PetLifeStage::Hatchling, PetLifeStage::Child, PetLifeStage::Youth, PetLifeStage::Adult}) {
    for (const auto branch :
         {PetPersonalityBranch::Foodie, PetPersonalityBranch::Affectionate, PetPersonalityBranch::Active}) {
      for (const uint8_t bond : {uint8_t{10}, uint8_t{50}, uint8_t{90}}) {
        PetCoreState p = {};
        p.stage = stage;
        p.branch = branch;
        p.bond = bond;
        const char* line = petTalkLine(p, 5);
        fits = fits && line != nullptr && std::strlen(line) <= 40;
      }
    }
  }
  check(fits, "every talk line exists and fits the speech bubble");

  PetCoreState before = youth;
  before.stage = PetLifeStage::Adult;
  const PetCoreState snapshot = before;
  petTalkLine(before, 2);
  check(before.growth == snapshot.growth && before.bond == snapshot.bond && before.needs.food == snapshot.needs.food &&
            before.needs.joy == snapshot.needs.joy && before.needs.energy == snapshot.needs.energy,
        "talking changes no stats");
}

void testTuckIn() {
  PetCoreState egg = petNewEgg();
  petTuckIn(egg);
  check(egg.activity != PetActivity::Sleeping, "an egg is not put to bed");

  PetCoreState s = {};
  s.activity = PetActivity::Eating;
  petTuckIn(s);
  check(s.activity == PetActivity::Sleeping, "leaving mid-action still puts it to bed");
  petTuckIn(s);
  check(s.activity == PetActivity::Sleeping, "and an already sleeping rabbit stays so");

  // The reason it exists: a day away awake costs 17 love; a day away asleep costs none.
  PetCoreState awake = {};
  PetCoreState tucked = {};
  petTuckIn(tucked);
  pet_core_advance_minutes(awake, 24 * 60, profile(), true);
  pet_core_advance_minutes(tucked, 24 * 60, profile(), true);
  check(awake.bond == 1 && awake.needs.energy == 0, "a rabbit left awake for a day is exhausted and has lost its love");
  check(tucked.bond == 18 && tucked.care_mistakes == 0, "one put to bed loses nothing");
  check(petWakeIfRested(tucked) && tucked.needs.energy == 100, "and wakes fully rested when you come back");
  check(tucked.needs.food == 30 && tucked.needs.joy == 35, "a little hungry, which it says");

  PetCoreState brief = {};
  brief.needs.energy = 50;
  petTuckIn(brief);
  pet_core_advance_minutes(brief, 3, profile(), true);
  check(brief.activity == PetActivity::Sleeping && !petWakeIfRested(brief) && brief.needs.energy == 68,
        "back after three minutes, it is still asleep: that is when WAKE UP shows");
}

constexpr uint32_t kDayStart = 20000u * 86400u;  // 00:00 UTC of an arbitrary day

void testOutingPlan() {
  PetOutingPlan plan;
  check(!pet_outing_plan_day(plan, 0, 0, 0, 0), "no clock, no decision");

  // 08:00 UTC, and a roll that sends it out (0 % 5 < 2).
  const uint32_t morning = kDayStart + 8 * 3600;
  check(pet_outing_plan_day(plan, morning, 0, 0, 0), "the first look at a new day decides");
  check(plan.departure_epoch_seconds == kDayStart + 9 * 3600, "the earliest departure is 09:00 UTC");
  check(plan.return_epoch_seconds == plan.departure_epoch_seconds + 3600, "and the shortest trip is an hour");
  check(!pet_outing_plan_day(plan, morning + 60, 0, 0, 0), "a day is decided once");

  PetOutingPlan latest;
  pet_outing_plan_day(latest, morning, 1, 0xFFFFFFF0u, 0xFFFFFFF0u);
  check(
      latest.departure_epoch_seconds >= kDayStart + 9 * 3600 && latest.departure_epoch_seconds <= kDayStart + 16 * 3600,
      "it always leaves between 09:00 and 16:00");
  const uint32_t away = latest.return_epoch_seconds - latest.departure_epoch_seconds;
  check(away >= 3600 && away <= 7 * 3600, "and is gone one to seven hours");

  PetOutingPlan stays;
  pet_outing_plan_day(stays, morning, 2, 0, 0);
  check(pet_outing_plan_status(stays, morning) == PetOutingPlanStatus::StayingHome,
        "a roll of 2 in 5 or more stays home");
  int outings = 0;
  for (uint32_t r = 0; r < 10; ++r) {
    PetOutingPlan p;
    pet_outing_plan_day(p, morning, r, 0, 0);
    if (p.return_epoch_seconds != 0) ++outings;
  }
  check(outings == 4, "four rolls in ten go out");

  // Opened at 11:00, the earliest it can leave is ten minutes from now.
  PetOutingPlan lead;
  pet_outing_plan_day(lead, kDayStart + 11 * 3600, 0, 0, 0);
  check(lead.departure_epoch_seconds == kDayStart + 11 * 3600 + 600, "it never leaves in under ten minutes");

  PetOutingPlan late;
  const bool decided = pet_outing_plan_day(late, kDayStart + 15 * 3600 + 55 * 60, 0, 0, 0);
  check(decided && late.return_epoch_seconds == 0, "too late in the day to leave: it stays home");

  const uint32_t tomorrow = morning + 86400;
  check(pet_outing_plan_day(plan, tomorrow, 0, 0, 0), "and the next UTC day decides again");

  PetOutingPlan s = {};
  s.decision_day_key = 20000;
  s.departure_epoch_seconds = 1000;
  s.return_epoch_seconds = 5000;
  check(pet_outing_plan_status(s, 999) == PetOutingPlanStatus::Scheduled, "before it leaves: scheduled");
  check(pet_outing_plan_status(s, 1000) == PetOutingPlanStatus::Away, "at departure: away");
  check(pet_outing_plan_status(s, 4999) == PetOutingPlanStatus::Away &&
            pet_outing_plan_remaining_seconds(s, 4000) == 1000,
        "with the time left counted down");
  check(pet_outing_plan_status(s, 5000) == PetOutingPlanStatus::Completed, "at the return: completed");
  pet_outing_complete_plan(s);
  check(pet_outing_plan_status(s, 5000) == PetOutingPlanStatus::StayingHome && s.decision_day_key == 20000,
        "showing it clears the trip but keeps today's decision");
}

void testOutingSanitizeAndCodec() {
  PetOutingPlan bad;
  bad.decision_day_key = 5;
  bad.departure_epoch_seconds = 9000;
  bad.return_epoch_seconds = 8000;
  pet_outing_sanitize_plan(bad);
  check(bad.decision_day_key == 0 && bad.departure_epoch_seconds == 0,
        "a trip that returns before it leaves is dropped");
  PetOutingPlan orphan;
  orphan.departure_epoch_seconds = 100;
  orphan.return_epoch_seconds = 200;
  pet_outing_sanitize_plan(orphan);
  check(orphan.return_epoch_seconds == 0, "and so is one with no decision day");

  PetOutingPlan plan;
  plan.decision_day_key = 20000;
  plan.departure_epoch_seconds = 1728000000;
  plan.return_epoch_seconds = 1728010000;
  uint8_t bytes[kPetOutingPlanBytes];
  pet_outing_plan_encode(plan, bytes);
  PetOutingPlan back;
  check(pet_outing_plan_decode(bytes, back) && back.decision_day_key == 20000 &&
            back.departure_epoch_seconds == 1728000000 && back.return_epoch_seconds == 1728010000,
        "a plan survives a round trip");

  uint8_t flipped[kPetOutingPlanBytes];
  std::memcpy(flipped, bytes, sizeof(flipped));
  flipped[9] ^= 1;
  PetOutingPlan keep;
  check(!pet_outing_plan_decode(flipped, keep) && keep.decision_day_key == 0, "a flipped bit fails the checksum");
  flipped[0] = 'X';
  check(!pet_outing_plan_decode(flipped, keep), "and a foreign file is refused");
}

void testOutingSession() {
  PetOutingSession s;
  check(!pet_outing_active(s) && !pet_outing_start(s, 0, 0), "nothing to start with no duration");
  check(pet_outing_start(s, 1000, 60000) && s.phase == PetOutingPhase::Packing, "it starts by packing");
  check(!pet_outing_start(s, 1000, 60000), "and cannot start twice");
  check(!pet_outing_update(s, 2499), "packing takes 1.5 seconds");
  check(pet_outing_update(s, 2500) && s.phase == PetOutingPhase::Leaving, "then it leaves");
  check(pet_outing_update(s, 4300) && s.phase == PetOutingPhase::Away, "and is away");
  check(
      !pet_outing_update(s, 4300 + 59999) && pet_outing_update(s, 4300 + 60000) && s.phase == PetOutingPhase::Returning,
      "for exactly the time it was given");
  check(pet_outing_update(s, 64300 + 1700) && s.phase == PetOutingPhase::Reunion, "it returns");
  check(pet_outing_update(s, 66000 + 2300) && s.phase == PetOutingPhase::Home && !pet_outing_active(s),
        "and is home again");

  PetOutingSession c;
  pet_outing_resume_away(c, 0, 5000);
  check(c.phase == PetOutingPhase::Away, "opened mid-trip, it is already away");
  check(pet_outing_call_home(c, 100) && c.phase == PetOutingPhase::Returning, "CALL HER HOME brings it back");
  check(!pet_outing_call_home(c, 200), "but only while away");
  PetOutingSession w;
  pet_outing_start(w, 0, 5000);
  check(!pet_outing_call_home(w, 10), "not while it is still packing");

  PetOutingSession r;
  check(pet_outing_resume_returning(r, 50) && r.phase == PetOutingPhase::Returning,
        "opened after the return, the homecoming plays");

  PetOutingSession wrap;
  pet_outing_start(wrap, 0xFFFFFF00u, 100000);
  check(!pet_outing_update(wrap, 0xFFFFFF00u + 100) && pet_outing_update(wrap, 0xFFFFFF00u + 1500),
        "a deadline across the millisecond wrap still comes on time");
}

void testStageLabels() {
  PetCoreState s = {};
  check(std::strcmp(petStageLabel(s), "HATCHLING") == 0, "a hatchling");
  s.stage = PetLifeStage::Child;
  check(std::strcmp(petStageLabel(s), "CHILD") == 0, "a child, whatever its scores");
  s.stage = PetLifeStage::Egg;
  check(std::strcmp(petStageLabel(s), "EGG") == 0, "an egg");
  s.stage = PetLifeStage::Youth;
  check(std::strcmp(petStageLabel(s), "YOUTH") == 0, "a youth that has not chosen");
  s.branch = PetPersonalityBranch::Foodie;
  check(std::strcmp(petStageLabel(s), "FOODIE YOUTH") == 0, "a foodie youth");
  s.branch = PetPersonalityBranch::Affectionate;
  check(std::strcmp(petStageLabel(s), "HEART YOUTH") == 0, "affectionate reads as HEART");
  s.stage = PetLifeStage::Adult;
  check(std::strcmp(petStageLabel(s), "HEART ADULT") == 0, "in an adult too");
  s.branch = PetPersonalityBranch::Active;
  check(std::strcmp(petStageLabel(s), "ACTIVE ADULT") == 0, "and an active adult");
  s.branch = PetPersonalityBranch::Undecided;
  check(std::strcmp(petStageLabel(s), "ADULT") == 0, "an adult with no branch");

  bool fits = true;
  for (const auto stage :
       {PetLifeStage::Egg, PetLifeStage::Hatchling, PetLifeStage::Child, PetLifeStage::Youth, PetLifeStage::Adult}) {
    for (const auto branch : {PetPersonalityBranch::Undecided, PetPersonalityBranch::Foodie,
                              PetPersonalityBranch::Affectionate, PetPersonalityBranch::Active}) {
      PetCoreState p = {};
      p.stage = stage;
      p.branch = branch;
      fits = fits && std::strlen(petStageLabel(p)) <= 12;
    }
  }
  check(fits, "every title fits the header");
}

void testDailyGreeting() {
  check(!petDailyGreeting(0, 20000).visible, "no earlier visit, no greeting");
  check(!petDailyGreeting(20000, 20000).visible, "the same day, none");
  check(!petDailyGreeting(20001, 20000).visible, "a clock that went backwards, none");
  auto g = petDailyGreeting(20000, 20001);
  check(g.visible && g.absence_days == 1 && std::strcmp(g.message, "GOOD MORNING! I'M GLAD YOU'RE HERE.") == 0,
        "the next day");
  g = petDailyGreeting(20000, 20003);
  check(g.absence_days == 3 && std::strcmp(g.message, "WELCOME BACK! I SAVED YOUR SPOT.") == 0,
        "up to three days away");
  g = petDailyGreeting(20000, 20004);
  check(g.absence_days == 4 && std::strcmp(g.message, "YOU'RE BACK! LET'S TAKE TODAY GENTLY.") == 0,
        "longer than that");
  check(std::strlen(petDailyGreeting(1, 20).message) <= 40, "and it fits the bubble");
}

void testIdleAllowed() {
  PetCoreState s = {};
  check(petIdleAllowed(s), "a rested rabbit idles");
  s.needs.energy = 10;
  check(petIdleAllowed(s), "at 10 energy still");
  s.needs.energy = 9;
  check(!petIdleAllowed(s), "under 10 it stops");
  s.needs.energy = 0;
  check(!petIdleAllowed(s), "and at none");
  s.needs.energy = 80;
  s.activity = PetActivity::Sleeping;
  check(!petIdleAllowed(s), "a sleeping one does not");
  PetCoreState egg = petNewEgg();
  check(!petIdleAllowed(egg), "nor an egg");
}

void testSoundCues() {
  PetCoreState s = {};
  s.bond = 20;
  check(petSoundFor(s, PetPerformance::Eating, "X").id == BunnySoundId::Eat, "eating has its own cue");
  check(petSoundFor(s, PetPerformance::ReceivingPet, "X").id == BunnySoundId::CooShy, "a shy rabbit coos shyly");
  s.bond = 35;
  check(petSoundFor(s, PetPerformance::ReceivingPet, "X").id == BunnySoundId::CooWarm, "and warmly from love 35");
  check(petSoundFor(s, PetPerformance::Playing, "X").id == BunnySoundId::Play, "a rested rabbit plays");
  s.needs.energy = 9;
  check(petSoundFor(s, PetPerformance::Playing, "X").id == BunnySoundId::PlayTired,
        "under 10 energy the play is tired");
  s.needs.energy = 35;
  check(petSoundFor(s, PetPerformance::Playing, "X").id == BunnySoundId::Play, "but not at 35, which only looks tired");

  PetCoreState empty = {};
  empty.needs.energy = 0;
  check(petSoundFor(empty, PetPerformance::Eating, "X").id == BunnySoundId::VoiceTired &&
            petSoundFor(empty, PetPerformance::Playing, "X").id == BunnySoundId::VoiceTired,
        "an exhausted rabbit only sighs, whatever it was asked");
  check(petSoundFor(empty, PetPerformance::FallingAsleep, nullptr).id == BunnySoundId::Sleep, "except to fall asleep");
  check(petSoundFor(s, PetPerformance::Waking, nullptr).id == BunnySoundId::Wake, "and to wake");

  // Speaking: need first, then sulking, then personality, then love.
  PetCoreState v = {};
  v.stage = PetLifeStage::Adult;
  v.branch = PetPersonalityBranch::Active;
  v.bond = 90;
  check(petSoundFor(v, PetPerformance::Speaking, "X").id == BunnySoundId::VoiceActive,
        "an active adult has its own voice");
  v.branch = PetPersonalityBranch::Foodie;
  check(petSpeakingVoice(v) == BunnySoundId::VoiceFoodie, "so does a foodie");
  v.branch = PetPersonalityBranch::Affectionate;
  check(petSpeakingVoice(v) == BunnySoundId::VoiceAffectionate, "and an affectionate one");
  v.needs.food = 10;
  check(petSpeakingVoice(v) == BunnySoundId::VoiceHungry, "but hunger comes first");
  v.needs.food = 80;
  v.needs.energy = 20;
  check(petSpeakingVoice(v) == BunnySoundId::VoiceTired, "then tiredness");
  v.needs.energy = 80;
  v.needs.joy = 20;
  check(petSpeakingVoice(v) == BunnySoundId::VoiceSad, "then a sulk");
  PetCoreState c = {};
  c.bond = 10;
  check(petSpeakingVoice(c) == BunnySoundId::VoiceShy, "a hatchling it hardly knows is shy");
  c.bond = 50;
  check(petSpeakingVoice(c) == BunnySoundId::VoiceWarm, "warm in the middle");
  c.bond = 70;
  check(petSpeakingVoice(c) == BunnySoundId::VoiceClose, "close from love 70");
}

void testSoundVariantAndAlerts() {
  const uint8_t a = petSoundVariant("YUM YUM!");
  check(a < 3 && a == petSoundVariant("YUM YUM!"), "a line always gets the same pitch");
  int seen[3] = {0, 0, 0};
  const char* lines[] = {"YUM YUM!",     "THAT FEELS SO NICE!", "JUST VIBING.",        "HOP HOP HOP.",
                         "BIG STRETCH!", "DID YOU HEAR THAT?",  "CARROT. NOW. PLEASE."};
  for (const char* l : lines) ++seen[petSoundVariant(l)];
  check(seen[0] > 0 && seen[1] > 0 && seen[2] > 0, "and different lines use all three pitches");
  check(petSoundVariant(nullptr) < 3, "no line is fine");

  PetNeedAlerts alerts;
  PetCoreState s = {};
  check(!petHungerOnce(s, alerts).audible(), "a fed rabbit says nothing");
  s.needs.food = 25;
  check(petHungerOnce(s, alerts).id == BunnySoundId::VoiceHungry, "it announces hunger once");
  check(!petHungerOnce(s, alerts).audible() && !petHungerOnce(s, alerts).audible(),
        "and not again while it stays hungry");
  s.needs.food = 31;
  check(!petHungerOnce(s, alerts).audible(), "fed enough, it re-arms silently");
  s.needs.food = 20;
  check(petHungerOnce(s, alerts).audible(), "and announces the next hunger");

  PetNeedAlerts e;
  PetCoreState t = {};
  t.needs.energy = 0;
  t.activity = PetActivity::Sleeping;
  check(!petEmptyEnergyOnce(t, e).audible(), "a sleeper is not heard from");
  t.activity = PetActivity::Idle;
  check(petEmptyEnergyOnce(t, e).id == BunnySoundId::VoiceTired, "an exhausted rabbit sighs once");
  check(!petEmptyEnergyOnce(t, e).audible(), "not twice");
  t.needs.energy = 6;
  petEmptyEnergyOnce(t, e);
  t.needs.energy = 0;
  check(petEmptyEnergyOnce(t, e).audible(), "and again after it has rested");
  PetCoreState egg = petNewEgg();
  egg.needs.energy = 0;
  PetNeedAlerts fresh;
  check(!petEmptyEnergyOnce(egg, fresh).audible(), "an egg is silent");

  check(petTooTiredLine(egg) == nullptr, "an egg is never too tired");
  PetCoreState zero = {};
  zero.needs.energy = 0;
  check(petTooTiredLine(zero) != nullptr && std::strlen(petTooTiredLine(zero)) <= 40,
        "an exhausted rabbit refuses, in a line that fits");
  zero.needs.energy = 1;
  check(petTooTiredLine(zero) == nullptr, "with a little left it does not");
}

void testToneVariant() {
  static const ToneNote notes[] = {{1000, 50, 0}};
  ToneSequencer seq(fakeStart, fakeStop);
  g_log.clear();
  g_clock = 0;
  seq.play(notes, 1, g_clock, 1);
  check(g_log.back() == "on 1060@0", "variant 1 is 6% higher");
  seq.stop();
  seq.play(notes, 1, g_clock, 2);
  check(g_log.back() == "on 940@0", "variant 2 is 6% lower");
  seq.stop();
  seq.play(notes, 1, g_clock, 0);
  check(g_log.back() == "on 1000@0", "variant 0 is as written");
}

void testEggTaps() {
  PetCoreState egg = petNewEgg();
  check(petEggTaps(egg) == 0, "a new egg has had no taps");
  petSetEggTaps(egg, 1);
  check(petEggTaps(egg) == 1 && egg.stage == PetLifeStage::Egg, "one tap");
  petSetEggTaps(egg, 2);
  PetSaveRecord rec = pet_save_make_record(egg, 1, 1'800'000'000);
  check(pet_save_validate(rec) && petEggTaps(rec.state) == 2, "taps survive being saved and loaded");
  pet_core_sanitize(egg, profile());
  check(petEggTaps(egg) == 2, "and a sanitize pass");
  petSetEggTaps(egg, 9);
  check(petEggTaps(egg) == 2, "the count stops at two: the third tap hatches it");
  PetCoreState old = petNewEgg();
  old.growth = 10;
  check(petEggTaps(old) == 0, "an egg saved before this, with growth 10, has no taps");

  PetEnvironmentSnapshot env = {};
  env.rtc_valid = true;
  env.rtc_epoch_seconds = 1'800'000'000;
  petSetEggTaps(egg, 2);
  pet_core_apply_environment(egg, env, profile());
  env.rtc_epoch_seconds += 7200;
  pet_core_apply_environment(egg, env, profile());
  check(petEggTaps(egg) == 2 && egg.age_minutes == 0, "time passing neither ages the egg nor loses its taps");

  petHatch(egg);
  check(egg.growth == 10 && egg.stage == PetLifeStage::Hatchling && petEggTaps(egg) == 0,
        "hatching replaces the tap count with real growth");
}

void testStreakMilestone() {
  check(petStreakMilestone(3) == 3 && petStreakMilestone(7) == 7 && petStreakMilestone(30) == 30 &&
            petStreakMilestone(100) == 100,
        "3, 7, 30 and 100 days are milestones");
  check(petStreakMilestone(0) == 0 && petStreakMilestone(2) == 0 && petStreakMilestone(8) == 0 &&
            petStreakMilestone(99) == 0,
        "no others");

  PetCoreState s = {};
  for (uint32_t day = 0; day < 3; ++day) {
    const uint16_t streak = s.care_streak;
    const uint16_t best = s.best_care_streak;
    pet_core_apply_action_for_day(s, PetCoreAction::Pet, profile(), kDay + day);
    const uint16_t m = petCareMilestone(streak, best, s);
    check(m == (day == 2 ? 3 : 0), day == 2 ? "the third day in a row is celebrated" : "days one and two are not");
  }
  const uint16_t streak = s.care_streak;
  const uint16_t best = s.best_care_streak;
  pet_core_apply_action_for_day(s, PetCoreAction::Feed, profile(), kDay + 2);
  check(petCareMilestone(streak, best, s) == 0, "a second care on the same day does not repeat it");

  // Break the streak and rebuild it to three: the record was already set, so no replay.
  pet_core_apply_action_for_day(s, PetCoreAction::Pet, profile(), kDay + 10);
  check(s.care_streak == 1 && s.best_care_streak == 3, "a missed day restarts the streak");
  uint16_t replayed = 0;
  for (uint32_t d = 11; d < 13; ++d) {
    const uint16_t st = s.care_streak;
    const uint16_t bs = s.best_care_streak;
    pet_core_apply_action_for_day(s, PetCoreAction::Pet, profile(), kDay + d);
    replayed += petCareMilestone(st, bs, s);
  }
  check(s.care_streak == 3 && replayed == 0, "rebuilding to three days does not replay the milestone");
  for (uint32_t d = 13; d < 17; ++d) {
    const uint16_t st = s.care_streak;
    const uint16_t bs = s.best_care_streak;
    pet_core_apply_action_for_day(s, PetCoreAction::Pet, profile(), kDay + d);
    replayed += petCareMilestone(st, bs, s);
  }
  check(s.care_streak == 7 && replayed == 7, "but a new best of seven is celebrated");
}

void testEvolutionText() {
  PetCoreState c = {};
  c.stage = PetLifeStage::Child;
  PetCoreState y = {};
  y.stage = PetLifeStage::Youth;
  y.branch = PetPersonalityBranch::Affectionate;
  PetCoreState a = {};
  a.stage = PetLifeStage::Adult;
  a.branch = PetPersonalityBranch::Foodie;
  check(std::strcmp(petEvolutionTitle(c, 2), "LOOK! I GREW!") == 0, "the child reveal");
  check(std::strcmp(petEvolutionTitle(y, 2), "I FOUND MY PATH!") == 0, "the youth reveal");
  check(std::strcmp(petEvolutionTitle(a, 2), "I'M ALL GROWN UP!") == 0, "the adult reveal");
  check(std::strcmp(petEvolutionCaption(y, 2), "MY HEART PATH BEGINS!") == 0, "a heart youth");
  check(std::strcmp(petEvolutionCaption(a, 2), "THE FOODIE IN ME GREW STRONG!") == 0, "a foodie adult");
  check(std::strcmp(petEvolutionCaption(c, 2), "WELCOME TO THE CHILD STAGE!") == 0, "the child stage");
  bool fits = true;
  for (const PetCoreState* p : {&c, &y, &a}) {
    for (int f = 0; f < 3; ++f) {
      fits = fits && std::strlen(petEvolutionTitle(*p, f)) <= 30 && std::strlen(petEvolutionCaption(*p, f)) <= 32;
    }
  }
  check(fits, "every line of the scene fits the screen");
  check(std::strcmp(petEvolutionTitle(c, 0), petEvolutionTitle(c, 1)) != 0,
        "and the three frames say different things");
}

bool stageIn(const PetLifeStage s, const PetLifeStage lo, const PetLifeStage hi) {
  return static_cast<uint8_t>(s) >= static_cast<uint8_t>(lo) && static_cast<uint8_t>(s) <= static_cast<uint8_t>(hi);
}

// How many lines the table could give: the same filter as the picker, without the recent history.
size_t poolSize(const PetDialogueContext ctx, const PetLifeStage stage, const uint8_t bond,
                const PetPersonalityBranch branch) {
  size_t n = 0;
  size_t count = 0;
  const PetDialogueEntry* e = pet_dialogue_entries(count);
  for (size_t i = 0; i < count; ++i) {
    if (e[i].context == ctx && stageIn(stage, e[i].minimum_stage, e[i].maximum_stage) && bond >= e[i].minimum_bond &&
        bond <= e[i].maximum_bond && (e[i].branch == PetPersonalityBranch::Undecided || e[i].branch == branch)) {
      ++n;
    }
  }
  return n;
}

const PetDialogueEntry* entryFor(const char* text) {
  size_t count = 0;
  const PetDialogueEntry* e = pet_dialogue_entries(count);
  for (size_t i = 0; i < count; ++i) {
    if (std::strcmp(e[i].text, text) == 0) return &e[i];
  }
  return nullptr;
}

void testDialoguePoolFloors() {
  const PetLifeStage stages[] = {PetLifeStage::Hatchling, PetLifeStage::Child, PetLifeStage::Youth,
                                 PetLifeStage::Adult};
  const PetPersonalityBranch none = PetPersonalityBranch::Undecided;
  bool care = true;
  bool talk = true;
  bool idle = true;
  bool sleep = true;
  for (const auto stage : stages) {
    care = care && poolSize(PetDialogueContext::Feed, stage, 50, none) >= 8 &&
           poolSize(PetDialogueContext::Pet, stage, 50, none) >= 8 &&
           poolSize(PetDialogueContext::Play, stage, 50, none) >= 8;
    for (const uint8_t bond : {uint8_t{10}, uint8_t{50}, uint8_t{90}})
      talk = talk && poolSize(PetDialogueContext::Talk, stage, bond, none) >= 14;
    idle = idle && poolSize(PetDialogueContext::Idle, stage, 50, none) >= 22;
    sleep = sleep && poolSize(PetDialogueContext::Sleep, stage, 50, none) >= 12;
  }
  check(care, "feeding, petting and playing each have at least 8 lines at every stage");
  check(talk, "talking has at least 14 at every stage and love level, so five remembered lines never loop it");
  check(idle, "idle chatter has at least 22");
  check(sleep, "and dreams at least 12");
  check(poolSize(PetDialogueContext::Feed, PetLifeStage::Adult, 50, PetPersonalityBranch::Foodie) >=
            poolSize(PetDialogueContext::Feed, PetLifeStage::Adult, 50, none) + 5,
        "a foodie adult has its own feeding lines on top");
  check(poolSize(PetDialogueContext::Feed, PetLifeStage::Hatchling, 50, PetPersonalityBranch::Foodie) ==
            poolSize(PetDialogueContext::Feed, PetLifeStage::Hatchling, 50, none),
        "a hatchling has none, whatever branch it carries");
  bool parts = true;
  for (const auto ctx : {PetDialogueContext::Morning, PetDialogueContext::Afternoon, PetDialogueContext::Evening,
                         PetDialogueContext::Night}) {
    parts = parts && poolSize(ctx, PetLifeStage::Adult, 50, none) >= 5;
  }
  check(parts, "every part of the day has at least 5 lines");
  check(
      poolSize(PetDialogueContext::Homecoming, PetLifeStage::Child, 50, PetPersonalityBranch::Foodie) == 3 &&
          poolSize(PetDialogueContext::Homecoming, PetLifeStage::Child, 50, PetPersonalityBranch::Affectionate) == 3 &&
          poolSize(PetDialogueContext::Homecoming, PetLifeStage::Child, 50, PetPersonalityBranch::Active) == 3,
      "each souvenir has three homecoming lines");
}

void testDialogueBranches() {
  bool leaked = false;
  for (const auto stage : {PetLifeStage::Hatchling, PetLifeStage::Child}) {
    for (uint32_t r = 0; r < 200; ++r) {
      PetCoreState s = {};
      s.stage = stage;
      for (const auto ctx : {PetDialogueContext::Feed, PetDialogueContext::Pet, PetDialogueContext::Play}) {
        const PetDialogueEntry* e = pet_dialogue_pick(s, ctx, r);
        leaked = leaked || (e != nullptr && e->branch != PetPersonalityBranch::Undecided);
      }
    }
  }
  check(!leaked, "a hatchling or child never gets a personality line");

  bool wrong = false;
  bool sawOwn = false;
  for (uint32_t r = 0; r < 300; ++r) {
    PetCoreState s = {};
    s.stage = PetLifeStage::Adult;
    s.branch = PetPersonalityBranch::Foodie;
    const PetDialogueEntry* e = pet_dialogue_pick(s, PetDialogueContext::Pet, r);
    wrong = wrong ||
            (e != nullptr && e->branch != PetPersonalityBranch::Undecided && e->branch != PetPersonalityBranch::Foodie);
    sawOwn = sawOwn || (e != nullptr && e->branch == PetPersonalityBranch::Foodie);
  }
  check(!wrong, "a foodie never says what an affectionate or active rabbit would");
  check(sawOwn, "but does say its own");

  PetCoreState s = {};
  std::set<uint16_t> ids;
  for (int i = 0; i < 6; ++i) ids.insert(pet_dialogue_pick(s, PetDialogueContext::Feed, 3)->id);
  check(ids.size() == 6, "six feedings in a row give six different lines, not YUM YUM every time");
}

void testDayParts() {
  check(petDayPart(-1) == PetDialogueContext::Idle && petDayPart(24) == PetDialogueContext::Idle,
        "no known hour: no time of day");
  check(petDayPart(4) == PetDialogueContext::Night && petDayPart(5) == PetDialogueContext::Morning,
        "morning starts at 05:00");
  check(petDayPart(11) == PetDialogueContext::Morning && petDayPart(12) == PetDialogueContext::Afternoon,
        "afternoon at 12:00");
  check(petDayPart(17) == PetDialogueContext::Afternoon && petDayPart(18) == PetDialogueContext::Evening,
        "evening at 18:00");
  check(petDayPart(22) == PetDialogueContext::Evening && petDayPart(23) == PetDialogueContext::Night &&
            petDayPart(0) == PetDialogueContext::Night,
        "night from 23:00");

  bool never = true;
  bool morning = false;
  for (uint32_t r = 0; r < 200; ++r) {
    PetCoreState s = {};
    const char* noHour = petIdleBubble(s, -1, r);
    never = never && noHour != nullptr && entryFor(noHour)->context == PetDialogueContext::Idle;
    PetCoreState m = {};
    const char* am = petIdleBubble(m, 9, r);
    if (r % 4 == 0)
      morning = morning || entryFor(am)->context == PetDialogueContext::Morning;
    else
      never = never && entryFor(am)->context == PetDialogueContext::Idle;
  }
  check(never, "without a clock it only ever makes everyday chatter, and at 09:00 three times in four");
  check(morning, "and one time in four it talks about the morning");
}

void testDreamsAndHomecoming() {
  PetCoreState s = {};
  const char* dream = petDreamLine(s, 4);
  check(dream != nullptr && entryFor(dream)->context == PetDialogueContext::Sleep, "dreams come from the sleep lines");

  bool right = true;
  for (const auto branch :
       {PetPersonalityBranch::Foodie, PetPersonalityBranch::Affectionate, PetPersonalityBranch::Active}) {
    for (uint32_t r = 0; r < 12; ++r) {
      PetCoreState p = {};
      p.stage = PetLifeStage::Adult;
      p.branch = branch;
      const char* line = petHomecomingLine(p, r);
      right = right && line != nullptr && entryFor(line)->context == PetDialogueContext::Homecoming &&
              entryFor(line)->branch == branch;
    }
  }
  check(right, "a rabbit comes home speaking about its own souvenir");
  bool child = true;
  for (uint32_t r = 0; r < 12; ++r) {
    PetCoreState p = {};
    p.stage = PetLifeStage::Child;
    const char* line = petHomecomingLine(p, r);
    child = child && line != nullptr && entryFor(line)->branch == PetPersonalityBranch::Active;
  }
  check(child, "and a child with no personality yet, carrying the default souvenir, speaks as the active one");
}

void testTalkVariety() {
  std::set<std::string> shy;
  for (uint32_t r = 0; r < 600; ++r) {
    PetCoreState s = {};
    s.bond = 20;
    shy.insert(petTalkLine(s, r));
  }
  check(shy.size() == poolSize(PetDialogueContext::Talk, PetLifeStage::Hatchling, 20, PetPersonalityBranch::Undecided),
        "every talking line can come up: the choices do not correlate");

  std::set<std::string> youth;
  int own = 0;
  for (uint32_t r = 0; r < 600; ++r) {
    PetCoreState s = {};
    s.stage = PetLifeStage::Youth;
    s.branch = PetPersonalityBranch::Foodie;
    s.bond = 20;
    const char* line = petTalkLine(s, r);
    youth.insert(line);
    if (std::strcmp(line, "WANT TO SHARE A SNACK?") == 0) ++own;
  }
  check(own == 200, "a youth speaks in character exactly a third of the time");
  check(youth.size() == poolSize(PetDialogueContext::Talk, PetLifeStage::Youth, 20, PetPersonalityBranch::Foodie) + 1,
        "and otherwise draws on the whole pool");
}

}  // namespace

int main() {
  testDialoguePoolFloors();
  testDialogueBranches();
  testDayParts();
  testDreamsAndHomecoming();
  testTalkVariety();
  testEggTaps();
  testStreakMilestone();
  testEvolutionText();
  testSoundCues();
  testSoundVariantAndAlerts();
  testToneVariant();
  testStageLabels();
  testDailyGreeting();
  testIdleAllowed();
  testOutingPlan();
  testOutingSanitizeAndCodec();
  testOutingSession();
  testTuckIn();
  testTalkLine();
  testHomeLines();
  testToneSequencer();
  testSettingsCodec();
  testIdleScheduler();
  testSleep();
  testDialogueTable();
  testDialoguePick();
  testDialogueContext();
  testEggHatches();
  testEggArtExists();
  testLifecycleStep();
  testEveryPoseHasArt();
  testArtNames();
  testIdleFrameFollowsMood();
  testGrowthLimit();
  testCareIsPaced();
  testCareStreak();
  testPlayCostsEnergy();
  testRestToggles();
  testOfflineTimeIsGentleAndBounded();
  testCareMistake();
  testMood();
  testEvolution();
  testPersonality();
  testEnvironmentAdvancesByDifference();
  testSanitize();
  testSaveRecord();
  testSlotSelection();
  testWallClockAdapter();
  std::printf("%s %d checks, %d failed\n", failures == 0 ? "PASS" : "FAIL", checks, failures);
  return failures == 0 ? 0 : 1;
}
