#include "BunnyActivity.h"

#include <Arduino.h>
#include <GfxRenderer.h>
#include <Logging.h>
#include <Memory.h>
#include <esp_random.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <ctime>

#include "../../components/UITheme.h"
#include "../Shelf.h"
#include "../ui/Toybox.h"
#include "../ui/ToyboxFonts.h"
#include "../ui/ToyboxIcons.h"
#include "../ui/ToyboxTheme.h"
#include "BunnyScene.h"
#include "PetLifecycle.h"
#include "PetLines.h"
#include "PetText.h"
#include "PetTime.h"
#include "fontIds.h"

namespace fui = freeink::ui;

namespace {

constexpr int kMargin = 24;
// The header gear's action, routed back through the band's own interaction table.
constexpr freeink::ui::ActionId kActionSettings = 1;
// Settings rows: one per switch, Toybox outlined rows with an ON/OFF chip.
constexpr int kSettingsRowHeight = 92;
constexpr int kSettingsRowGap = 12;
constexpr int kSettingsRowPad = 18;
constexpr int kChipWidth = 96;
constexpr int kChipHeight = 48;
constexpr int kGrowthSegments = 6;
constexpr int kSegmentWidth = 39;
constexpr int kSegmentGap = 4;
constexpr int kSegmentHeight = 6;
// How long the feeding, petting or playing pose shows before the rabbit idles again.
constexpr unsigned long kPoseMs = 1500;
constexpr unsigned long kHatchedMs = 2400;
// Bunny's three evolution frames: the old form, the new one as a silhouette, then revealed.
constexpr unsigned long kEvolveFrameMs[3] = {1300, 1400, 2600};
constexpr unsigned long kProudMs = 1500;
constexpr unsigned long kJumpMs = 1900;
constexpr unsigned long kMinuteMs = 60000;
constexpr uint8_t kHatchTaps = 3;
// How long an idle action's frame shows before the rabbit settles again.
constexpr unsigned long kIdleMs = 1800;
// How long a line from TALK stays in the bubble.
constexpr unsigned long kTalkMs = 4000;
// Bunny plays the homecoming only if the device wakes within five minutes of the return. This one
// is opened at any time, so a rabbit that came back since you last looked still gets its welcome.
constexpr uint32_t kWelcomeBackSeconds = 24U * 3600U;
constexpr unsigned long kOutingCheckMs = 5000;
constexpr unsigned long kAwayRedrawMs = 60000;
// Sleep refreshes once a minute, which is how fast energy comes back (6 a minute).
constexpr unsigned long kSleepTickMs = 60000;

// The three paths a child can take into youth; Bunny's wording.
struct Path {
  const char* title;
  const char* name;
  PetPersonalityBranch branch;
};
constexpr Path kPaths[] = {
    {"SHARE A SNACK", "FOODIE PATH", PetPersonalityBranch::Foodie},
    {"STAY CLOSE", "AFFECTIONATE PATH", PetPersonalityBranch::Affectionate},
    {"RACE OUTSIDE", "ACTIVE PATH", PetPersonalityBranch::Active},
};
constexpr int kPathHeight = 110;
constexpr int kPathGap = 18;

bool due(const unsigned long until) { return static_cast<long>(millis() - until) >= 0; }

PetIdleFrame frameFor(const PetIdleAction action) {
  switch (action) {
    case PetIdleAction::Blink:
      return PetIdleFrame::Blink;
    case PetIdleAction::EarTwitch:
      return PetIdleFrame::EarTwitch;
    case PetIdleAction::LookAround:
      return PetIdleFrame::LookAround;
    case PetIdleAction::Stretch:
      return PetIdleFrame::Stretch;
    case PetIdleAction::Hungry:
      return PetIdleFrame::Hungry;
    case PetIdleAction::Tired:
      return PetIdleFrame::Tired;
    case PetIdleAction::None:
    default:
      return PetIdleFrame::Normal;
  }
}

}  // namespace

std::unique_ptr<Activity> BunnyActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return makeUniqueNoThrow<BunnyActivity>(renderer, mappedInput);
}

void BunnyActivity::advance(const bool offline) {
  pet_core_apply_environment(pet_, petEnvironment(static_cast<int64_t>(time(nullptr)), offline),
                             pet_core_production_profile());
}

void BunnyActivity::persist() {
  const int64_t now = static_cast<int64_t>(time(nullptr));
  // Saved with 0 when the clock is untrusted: the stamp is only a diagnostic.
  store_.save(pet_, clockfloor::trusted(now) ? static_cast<uint32_t>(now) : 0U);
}

void BunnyActivity::catchUp(const bool offline) {
  advance(offline);
  persist();
  LOG_INF("BNY", "stage=%s food=%u joy=%u energy=%u growth=%u age=%um", pet_core_stage_name(pet_.stage),
          pet_.needs.food, pet_.needs.joy, pet_.needs.energy, pet_.growth, static_cast<unsigned>(pet_.age_minutes));
}

bool BunnyActivity::loadRabbit() {
  char name[40];
  const PetIdleFrame frame = idleActive_ ? idleFrame_ : petIdleFrameFor(pet_);
  petArtName(pet_, pose_, frame, false, name);
  if (!rabbit_.load(name)) return false;
  petArtName(pet_, pose_, frame, true, name);
  return rabbitMask_.load(name);
}

bool BunnyActivity::loadHomeArt() {
  nest_ = {};
  return room_.load("room") && loadRabbit() && feedIcon_.load("feed_icon") && talkIcon_.load("talk_icon") &&
         playIcon_.load("play_icon") && loveIcon_.load("love_icon");
}

bool BunnyActivity::loadEggArt() {
  const bool opened = screen_ == Screen::Hatched;
  char name[40];
  petEggName(eggTaps_, opened, false, name);
  if (!rabbit_.load(name)) return false;
  petEggName(eggTaps_, opened, true, name);
  return rabbitMask_.load(name) && nest_.load(petEggNestName(eggTaps_, opened));
}

void BunnyActivity::showHome() {
  screen_ = Screen::Home;
  pose_ = PetPose::Idle;
  idleActive_ = false;
  talkActive_ = false;
  outing_ = {};
  nextOutingCheckMs_ = millis() + kOutingCheckMs;
  nextMinuteMs_ = millis() + kMinuteMs;
  nextIdleMs_ = millis() + pet_idle_next_delay_ms(esp_random());
  artOk_ = loadHomeArt();
  sayHome();
  requestUpdate();
}

void BunnyActivity::sayHome() {
  // The first look on a new day greets you, unless the rabbit is too tired to be talking.
  if (greeting_ != nullptr && !petMustRest(pet_)) {
    message_ = greeting_;
    greeting_ = nullptr;
    return;
  }
  const char* line = petHomeLine(pet_, pet_core_production_profile(), esp_random());
  if (line != nullptr) {
    message_ = line;
    return;
  }
  const PetDialogueContext context = pet_dialogue_context_for_state(pet_);
  if (context == PetDialogueContext::Idle) {
    // Everyday chatter, now and then about the time of day.
    message_ = petIdleBubble(pet_, localHour(), esp_random());
  } else {
    say(context);
  }
}

int BunnyActivity::localHour() const {
  const time_t now = time(nullptr);
  if (!clockfloor::trusted(static_cast<int64_t>(now))) return -1;
  struct tm local = {};
  // Local time under the TZ the device was set to, not the UTC the pet's days are counted in.
  localtime_r(&now, &local);
  return local.tm_hour;
}

void BunnyActivity::say(const PetDialogueContext context) {
  const PetDialogueEntry* entry = pet_dialogue_pick(pet_, context, esp_random());
  message_ = entry ? entry->text : nullptr;
}

void BunnyActivity::onEnter() {
  Activity::onEnter();
  // The render task draws this activity's art and pet state on its own thread, and
  // starts as soon as requestUpdate() runs below. Everything that changes them,
  // here and in loop(), happens under the same lock render() holds.
  RenderLock lock;
  toybox::ensureFonts(renderer);
  store_.loadSettings(settings_);
  sound_.begin();
  sound_.setEnabled(settings_.sound);
  store_.loadPlan(plan_);
  if (!store_.load(pet_)) {
    pet_ = petNewEgg();
    LOG_INF("BNY", "No save: new egg");
  }
  pet_core_sanitize(pet_, pet_core_production_profile());
  const uint32_t previousDay = pet_.current_day_key;
  // A save written mid-action must not reopen mid-action.
  if (pet_.activity == PetActivity::Eating || pet_.activity == PetActivity::Playing ||
      pet_.activity == PetActivity::Petting || pet_.activity == PetActivity::Evolving) {
    pet_.activity = PetActivity::Idle;
  }
  catchUp(true);
  if (pet_.stage != PetLifeStage::Egg) greeting_ = petDailyGreeting(previousDay, pet_.current_day_key).message;

  // Loaded here and dropped in onExit(): render() runs per refresh and must not touch the SD card.
  if (pet_.stage == PetLifeStage::Egg) {
    screen_ = Screen::Egg;
    eggTaps_ = petEggTaps(pet_);
    artOk_ = loadEggArt();
    requestUpdate();
    return;
  }
  // Before the sleep check: a rabbit that is out, or just back, is not in its bed.
  if (reconcileOuting(true)) return;
  if (pet_.activity == PetActivity::Sleeping && !petWakeIfRested(pet_)) {
    dream_ = petDreamLine(pet_, esp_random());
    screen_ = Screen::Sleep;
    untilMs_ = millis() + kSleepTickMs;
    artOk_ = loadSleepArt();
    requestUpdate();
    return;
  }
  showHome();
  checkLifecycle();
}

void BunnyActivity::onExit() {
  sound_.end();
  advance(false);
  // Time away counts as offline minutes, which are kind to a sleeper and cruel to a
  // rabbit left awake; see petTuckIn().
  petTuckIn(pet_);
  persist();
  LOG_INF("BNY", "left: stage=%s activity=%s energy=%u", pet_core_stage_name(pet_.stage),
          pet_core_activity_name(pet_.activity), pet_.needs.energy);
  room_ = {};
  nest_ = {};
  rabbit_ = {};
  rabbitMask_ = {};
  feedIcon_ = {};
  talkIcon_ = {};
  playIcon_ = {};
  loveIcon_ = {};
  Activity::onExit();
}

// The first row under the shared Toybox header band, so Bunny starts where every other app does.
int BunnyActivity::bodyTop() const { return toybox::kBodyTop; }

// Room sits below the speech bubble, which overlaps its top band.
// The room starts 20 px lower than the stat rows' end so the bubble, which overlaps the room's top
// band, has air between it and the ENERGY row instead of touching it.
int BunnyActivity::roomY() const { return bodyTop() + 140; }

int BunnyActivity::bubbleY() const { return bodyTop() + 104; }

int BunnyActivity::actionBarY() const { return roomY() + room_.height() + 12; }

bool BunnyActivity::loadSleepArt() { return nest_.load(sleepFrame_ ? "sleep_scene_b" : "sleep_scene_a"); }

int BunnyActivity::energyRowY() const {
  return bodyTop() + renderer.getLineHeight(UI_12_FONT_ID) + 4 + kSegmentHeight + 16;
}

int BunnyActivity::nestY() const { return bodyTop() + 110; }

int BunnyActivity::wakeButtonY() const { return nestY() + nest_.height() + 24; }

void BunnyActivity::rest() {
  advance(false);
  pet_core_apply_action(pet_, PetCoreAction::Rest, pet_core_production_profile());
  persist();
  sound_.play(petSoundFor(
      pet_, pet_.activity == PetActivity::Sleeping ? PetPerformance::FallingAsleep : PetPerformance::Waking, nullptr));
  if (pet_.activity == PetActivity::Sleeping) {
    dream_ = petDreamLine(pet_, esp_random());
    screen_ = Screen::Sleep;
    untilMs_ = millis() + kSleepTickMs;
    artOk_ = loadSleepArt();
    requestUpdate();
  } else {
    showHome();
  }
}

int BunnyActivity::rabbitX() const { return (renderer.getScreenWidth() - rabbit_.width()) / 2; }

int BunnyActivity::rabbitY(const int roomTop) const { return roomTop + 185 - rabbit_.height() / 2; }

bool BunnyActivity::onRabbit(const int x, const int y) const {
  const int left = rabbitX();
  const int top = rabbitY(roomY());
  return rabbit_.loaded() && x >= left && x < left + rabbit_.width() && y >= top && y < top + rabbit_.height();
}

bool BunnyActivity::reconcileOuting(const bool initial) {
  const int64_t now = static_cast<int64_t>(time(nullptr));
  // The plan keeps 32-bit epoch seconds (to 2106), and an unset clock has no day to decide.
  if (pet_.stage == PetLifeStage::Egg || !clockfloor::trusted(now) || now > INT64_C(0xFFFFFFFF)) return false;
  const uint32_t t = static_cast<uint32_t>(now);

  if (pet_outing_plan_day(plan_, t, esp_random(), esp_random(), esp_random())) store_.savePlan(plan_);
  const PetOutingPlanStatus status = pet_outing_plan_status(plan_, t);

  if (status == PetOutingPlanStatus::Completed) {
    if (plan_.return_epoch_seconds == 0U) return false;
    if (initial && t - plan_.return_epoch_seconds <= kWelcomeBackSeconds &&
        pet_outing_resume_returning(outing_, millis())) {
      startOutingScreen();
      return true;
    }
    // Back long ago, or the app was already open: nothing to show, so settle it.
    pet_outing_complete_plan(plan_);
    store_.savePlan(plan_);
    return false;
  }
  if (status != PetOutingPlanStatus::Away) return false;
  // Leaving takes an awake rabbit at home. Opening the app mid-trip does not: it was out all along.
  if (!initial && pet_.activity == PetActivity::Sleeping) return false;

  const uint32_t remainingMs = pet_outing_plan_remaining_seconds(plan_, t) * 1000U;
  const bool started = initial ? pet_outing_resume_away(outing_, millis(), remainingMs)
                               : pet_outing_start(outing_, millis(), remainingMs);
  if (!started) return false;
  startOutingScreen();
  return true;
}

void BunnyActivity::startOutingScreen() {
  screen_ = Screen::Outing;
  pose_ = PetPose::Idle;
  idleActive_ = false;
  talkActive_ = false;
  if (outing_.phase == PetOutingPhase::Away) beginAway();
  artOk_ = loadHomeArt();
  requestUpdate();
}

void BunnyActivity::beginAway() {
  advance(false);
  pet_.activity = PetActivity::Sleeping;
  persist();
  nextAwayRedrawMs_ = millis() + kAwayRedrawMs;
}

void BunnyActivity::finishOuting() {
  // The whole time out counts as offline, and as sleep: it comes home rested, a little hungry.
  advance(true);
  if (pet_.activity == PetActivity::Sleeping) pet_.activity = PetActivity::Idle;
  pet_outing_complete_plan(plan_);
  store_.savePlan(plan_);
  persist();
  showHome();
}

void BunnyActivity::tooTired() {
  message_ = petTooTiredLine(pet_);
  sound_.play(petSoundFor(pet_, PetPerformance::Speaking, message_));
  // Held like a line from TALK, then the bubble goes back to asking to be tucked in.
  talkActive_ = true;
  talkUntilMs_ = millis() + kTalkMs;
  nextIdleMs_ = talkUntilMs_ + pet_idle_next_delay_ms(esp_random());
  requestUpdate();
}

void BunnyActivity::talk() {
  advance(false);
  message_ = petTalkLine(pet_, esp_random());
  sound_.play(petSoundFor(pet_, PetPerformance::Speaking, message_));
  talkActive_ = true;
  talkUntilMs_ = millis() + kTalkMs;
  // Hold the idle animation back, or it would replace the line.
  nextIdleMs_ = talkUntilMs_ + pet_idle_next_delay_ms(esp_random());
  const bool wasIdleFrame = idleActive_;
  idleActive_ = false;
  if (wasIdleFrame) loadRabbit();
  requestUpdate();
}

void BunnyActivity::care(const int cell) {
  static constexpr PetCoreAction kActions[] = {PetCoreAction::Feed, PetCoreAction::Pet, PetCoreAction::Play};
  static constexpr PetPose kPoses[] = {PetPose::Feed, PetPose::Pet, PetPose::Play};
  static constexpr PetDialogueContext kContexts[] = {PetDialogueContext::Feed, PetDialogueContext::Pet,
                                                     PetDialogueContext::Play};
  // Time first, so the action lands on a pet that is current rather than on stale needs.
  advance(false);
  const uint16_t streakBefore = pet_.care_streak;
  const uint16_t bestBefore = pet_.best_care_streak;
  pet_core_apply_action(pet_, kActions[cell], pet_core_production_profile());
  if (const uint16_t days = petCareMilestone(streakBefore, bestBefore, pet_)) pendingMilestone_ = days;
  persist();
  pose_ = kPoses[cell];
  idleActive_ = false;
  talkActive_ = false;
  say(kContexts[cell]);
  const PetPerformance performance = cell == 0   ? PetPerformance::Eating
                                     : cell == 1 ? PetPerformance::ReceivingPet
                                                 : PetPerformance::Playing;
  sound_.play(petSoundFor(pet_, performance, message_));
  untilMs_ = millis() + kPoseMs;
  if (loadRabbit()) requestUpdate();
}

void BunnyActivity::toggleSwitch(const bool soundSwitch) {
  if (soundSwitch) {
    settings_.sound = !settings_.sound;
    sound_.setEnabled(settings_.sound);
    // A short coo when it comes on, so the owner knows it works.
    if (settings_.sound) sound_.play(BunnySoundId::CooWarm);
  } else {
    settings_.animation = !settings_.animation;
    if (!settings_.animation && idleActive_) {
      idleActive_ = false;
      loadRabbit();
    }
    nextIdleMs_ = millis() + pet_idle_next_delay_ms(esp_random());
  }
  store_.saveSettings(settings_);
  requestUpdate();
}

// What the settings screen lists, top to bottom. SOUND is there only where there is a buzzer.
// `soundSwitch` is the argument toggleSwitch() takes.
struct SettingsRowInfo {
  const char* label;
  const char* caption;
  bool soundSwitch;
};
constexpr SettingsRowInfo kSettingsRows[] = {
    {"SOUND", "THE RABBIT'S VOICE ON THE BUZZER", true},
    {"ANIMATION", "IDLE ACTIONS, TWO REDRAWS EACH", false},
};

void BunnyActivity::openSettings() {
  screen_ = Screen::Settings;
  requestUpdate();
}

void BunnyActivity::closeSettings() {
  screen_ = Screen::Home;
  requestUpdate();
}

// The one geometry both the drawing and the taps read.
static int settingsRowY(const int index) { return toybox::kBodyTop + index * (kSettingsRowHeight + kSettingsRowGap); }

void BunnyActivity::settingsTapped(const int x, const int y) {
  (void)x;
  int row = 0;
  for (const SettingsRowInfo& info : kSettingsRows) {
    if (info.soundSwitch && !sound_.available()) continue;
    const int top = settingsRowY(row++);
    if (y >= top && y < top + kSettingsRowHeight) {
      toggleSwitch(info.soundSwitch);
      return;
    }
  }
}

void BunnyActivity::runIdleAnimation() {
  if (idleActive_) {
    if (!due(idleUntilMs_)) return;
    idleActive_ = false;
    sayHome();
    if (loadRabbit()) requestUpdate();
    nextIdleMs_ = millis() + pet_idle_next_delay_ms(esp_random());
    return;
  }
  if (!due(nextIdleMs_)) return;

  const PetIdleAction action = pet_idle_select(pet_, lastIdle_[0], lastIdle_[1], esp_random());
  lastIdle_[1] = lastIdle_[0];
  lastIdle_[0] = action;
  idleFrame_ = frameFor(action);
  idleActive_ = true;
  idleUntilMs_ = millis() + kIdleMs;
  LOG_DBG("BNY", "idle %s", pet_idle_action_name(action));
  message_ = pet_idle_message(action, pet_.stage);
  // Only hunger is voiced, and once per hungry episode; every other idle frame is silent.
  if (action == PetIdleAction::Hungry) sound_.play(petHungerOnce(pet_, alerts_));
  if (loadRabbit()) requestUpdate();
}

void BunnyActivity::tapEgg() {
  if (++eggTaps_ >= kHatchTaps) {
    petHatch(pet_);
    persist();
    screen_ = Screen::Hatched;
    untilMs_ = millis() + kHatchedMs;
    sound_.play(BunnySoundId::Hatch);
  } else {
    // Each tap is kept, so leaving mid-hatch does not undo it.
    petSetEggTaps(pet_, eggTaps_);
    persist();
  }
  artOk_ = loadEggArt();
  requestUpdate();
}

void BunnyActivity::chooseTapped(const int y) {
  const int top = bodyTop() + 90;
  const int index = (y - top) / (kPathHeight + kPathGap);
  if (y < top || index >= static_cast<int>(sizeof(kPaths) / sizeof(kPaths[0]))) return;
  pet_core_choose_personality(pet_, kPaths[index].branch);
  persist();
  checkLifecycle();
}

void BunnyActivity::grow() {
  oldPet_ = pet_;
  pet_core_evolve(pet_, pet_core_production_profile());
  pet_.activity = PetActivity::Idle;
  persist();
  screen_ = Screen::Evolved;
  pose_ = PetPose::Idle;
  evolutionFrame_ = 0;
  untilMs_ = millis() + kEvolveFrameMs[0];
  artOk_ = loadSpriteFor(oldPet_, PetPose::Idle);
  requestUpdate();
}

bool BunnyActivity::loadSpriteFor(const PetCoreState& who, const PetPose pose) {
  char name[40];
  petArtName(who, pose, PetIdleFrame::Normal, false, name);
  if (!rabbit_.load(name)) return false;
  petArtName(who, pose, PetIdleFrame::Normal, true, name);
  return rabbitMask_.load(name);
}

void BunnyActivity::drawSprite2x(const int cx, const int cy, const bool silhouette) const {
  const int x = cx - rabbit_.width();
  const int y = cy - rabbit_.height();
  // The mask is the whole figure, so drawn black it is a silhouette; drawn white it cuts the art out of the page.
  rabbitMask_.draw(renderer, x, y, silhouette, false, 2);
  if (!silhouette) rabbit_.draw(renderer, x, y, true, false, 2);
}

void BunnyActivity::startCelebration() {
  celebrationDays_ = pendingMilestone_;
  pendingMilestone_ = 0;
  celebrationFrame_ = 0;
  screen_ = Screen::Celebrate;
  artOk_ = loadSpriteFor(pet_, PetPose::Pet) && loveIcon_.load("love_icon");
  untilMs_ = millis() + kProudMs;
  requestUpdate();
}

void BunnyActivity::minuteTick() {
  nextMinuteMs_ = millis() + kMinuteMs;
  const PetNeeds before = pet_.needs;
  const bool urgentBefore = petMustRest(pet_) || petIsLowOnEnergy(pet_);
  const PetIdleFrame frame = petIdleFrameFor(pet_);
  advance(false);
  // Nothing moved (an unset clock, say): no reason to repaint.
  if (memcmp(&before, &pet_.needs, sizeof(before)) == 0) return;
  sound_.play(petEmptyEnergyOnce(pet_, alerts_));
  if (urgentBefore != (petMustRest(pet_) || petIsLowOnEnergy(pet_))) sayHome();
  if (petIdleFrameFor(pet_) != frame) loadRabbit();
  requestUpdate();
}

void BunnyActivity::checkLifecycle() {
  switch (petLifecycleStep(pet_, pet_core_production_profile())) {
    case PetStep::ChoosePersonality:
      screen_ = Screen::Choose;
      requestUpdate();
      break;
    case PetStep::Evolve:
      grow();
      break;
    case PetStep::None:
      // Home keeps showing; a branch chosen by the scores may still have changed the label.
      requestUpdate();
      break;
  }
}

void BunnyActivity::loop() {
  sound_.update();

  // An app never names where Back goes; the shelf puts it back in whichever
  // folder opened it. See docs/shelf.md. The global back-swipe gesture arrives
  // as Button::Back too. Before the lock: leaving takes the lock itself.
  const bool back = mappedInput.wasReleased(MappedInputManager::Button::Back);
  if (back && screen_ != Screen::Settings) {
    shelf::leave(renderer, mappedInput);
    return;
  }

  // A repaint in flight holds the lock for the time it takes to draw; skip this tick
  // rather than stall input. The tap is read only after the lock, so it is not lost.
  // Back out of Settings waits for the lock instead, so the release is never dropped.
  RenderLock lock(back ? RenderLock::Mode::Blocking : RenderLock::Mode::Try);
  if (!lock.ownsLock()) return;
  if (back) {
    closeSettings();
    return;
  }
  int tapX = 0;
  int tapY = 0;
  const bool tapped = mappedInput.wasScreenTapped(tapX, tapY);

  switch (screen_) {
    case Screen::Egg:
      if (tapped && artOk_) tapEgg();
      break;
    case Screen::Hatched:
      if (tapped || due(untilMs_)) showHome();
      break;
    case Screen::Choose:
      if (tapped) chooseTapped(tapY);
      break;
    case Screen::Evolved:
      if (!artOk_) {
        if (tapped || due(untilMs_)) showHome();
      } else if (due(untilMs_)) {
        if (evolutionFrame_ < 2) {
          ++evolutionFrame_;
          // From the silhouette on, the scene is about the new form.
          if (evolutionFrame_ == 1) artOk_ = loadSpriteFor(pet_, PetPose::Idle);
          untilMs_ = millis() + kEvolveFrameMs[evolutionFrame_];
          requestUpdate();
        } else {
          showHome();
        }
      } else if (tapped && evolutionFrame_ == 2) {
        showHome();
      }
      break;
    case Screen::Celebrate:
      if (!artOk_ || due(untilMs_)) {
        if (artOk_ && celebrationFrame_ == 0) {
          celebrationFrame_ = 1;
          artOk_ = loadSpriteFor(pet_, PetPose::Play);
          untilMs_ = millis() + kJumpMs;
          requestUpdate();
        } else {
          showHome();
          checkLifecycle();
        }
      }
      break;
    case Screen::Outing:
      if (!artOk_) break;
      if (pet_outing_update(outing_, millis())) {
        if (outing_.phase == PetOutingPhase::Away) beginAway();
        // Home again: a line in the voice of the souvenir it brought.
        if (outing_.phase == PetOutingPhase::Reunion) message_ = petHomecomingLine(pet_, esp_random());
        if (outing_.phase == PetOutingPhase::Home) {
          finishOuting();
        } else {
          requestUpdate();
        }
      } else if (outing_.phase == PetOutingPhase::Away) {
        if (tapped && tapY >= actionBarY() && tapY < actionBarY() + 142) {
          if (pet_outing_call_home(outing_, millis())) requestUpdate();
        } else if (due(nextAwayRedrawMs_)) {
          // The time left is on screen, so it is redrawn once a minute.
          nextAwayRedrawMs_ = millis() + kAwayRedrawMs;
          requestUpdate();
        }
      }
      break;
    case Screen::Sleep:
      if (!artOk_) break;
      if (tapped && tapY >= wakeButtonY() && tapY < wakeButtonY() + 76) {
        rest();
      } else if (due(untilMs_)) {
        advance(false);
        if (petWakeIfRested(pet_)) {
          persist();
          sound_.play(petSoundFor(pet_, PetPerformance::Waking, nullptr));
          showHome();
        } else {
          sleepFrame_ = !sleepFrame_;
          dream_ = petDreamLine(pet_, esp_random());
          untilMs_ = millis() + kSleepTickMs;
          artOk_ = loadSleepArt();
          requestUpdate();
        }
      }
      break;
    case Screen::Settings:
      if (tapped) settingsTapped(tapX, tapY);
      break;
    case Screen::Home:
      if (!artOk_) break;
      if (pose_ != PetPose::Idle && due(untilMs_)) {
        pose_ = PetPose::Idle;
        pet_.activity = PetActivity::Idle;
        sayHome();
        // Playing may have used the last of its energy: it sighs once, after the cue for the play itself.
        sound_.play(petEmptyEnergyOnce(pet_, alerts_));
        if (loadRabbit()) requestUpdate();
        // Care just paid out growth: a streak milestone is shown first, and a stage can become due after.
        if (pendingMilestone_ != 0) {
          startCelebration();
        } else {
          checkLifecycle();
        }
      } else if (pose_ == PetPose::Idle && !tapped) {
        if (due(nextOutingCheckMs_)) {
          nextOutingCheckMs_ = millis() + kOutingCheckMs;
          if (reconcileOuting(false)) break;
        }
        if (due(nextMinuteMs_) && !talkActive_ && !idleActive_) minuteTick();
        if (talkActive_) {
          if (due(talkUntilMs_)) {
            talkActive_ = false;
            sayHome();
            requestUpdate();
          }
        } else if (settings_.animation && petIdleAllowed(pet_)) {
          runIdleAnimation();
        }
      } else if (pose_ == PetPose::Idle && tapped) {
        // The gear lives in the header band, which registered it when it was drawn.
        fui::InputSnapshot input{};
        input.touchReleased = true;
        input.touchX = static_cast<int16_t>(tapX);
        input.touchY = static_cast<int16_t>(tapY);
        if (interactions_.route(input).action == kActionSettings) {
          openSettings();
          break;
        }
        const int row = energyRowY();
        const bool onEnergy = tapX > renderer.getScreenWidth() / 2 && tapY >= row - 8 &&
                              tapY < row + renderer.getLineHeight(UI_12_FONT_ID) + 8;
        if (onEnergy && pet_.needs.energy < 100) {
          rest();
        } else if (tapY >= actionBarY() && tapY < actionBarY() + 142) {
          // An exhausted pet cannot be fed or played with; the same tap puts it to bed.
          const int cell = std::clamp(tapX * 3 / renderer.getScreenWidth(), 0, 2);
          if (petMustRest(pet_)) {
            tooTired();
          } else if (cell == 1) {
            talk();
          } else {
            care(cell);
          }
        } else if (onRabbit(tapX, tapY)) {
          // Same for the rabbit itself: "tap me to tuck me in" is addressed to it.
          if (petMustRest(pet_)) {
            rest();
          } else {
            care(1);
          }
        }
      }
      break;
  }
}

// Growth bar and the three needs, in Bunny's order: growth and love on top,
// fullness and energy beneath. The caller lays out from y.
void BunnyActivity::drawStats(const int y) const {
  const int sw = renderer.getScreenWidth();
  const auto& profile = pet_core_production_profile();
  char text[32];

  const uint16_t limit = pet_core_growth_limit(pet_, profile);
  if (pet_.growth >= limit) {
    snprintf(text, sizeof(text), "GROWTH %u", static_cast<unsigned>(pet_.growth));
  } else {
    snprintf(text, sizeof(text), "GROWTH %u / %u", static_cast<unsigned>(pet_.growth), static_cast<unsigned>(limit));
  }
  renderer.drawText(UI_12_FONT_ID, kMargin, y, text);

  // Each segment stands for a sixth of the stage; a started sixth counts as filled.
  const int filled = limit == 0 ? kGrowthSegments
                                : std::min<int>(kGrowthSegments, (pet_.growth * kGrowthSegments + limit - 1) / limit);
  const int barY = y + renderer.getLineHeight(UI_12_FONT_ID) + 4;
  for (int i = 0; i < kGrowthSegments; ++i) {
    const int x = kMargin + i * (kSegmentWidth + kSegmentGap);
    if (i < filled) {
      renderer.fillRect(x, barY, kSegmentWidth, kSegmentHeight);
    } else {
      renderer.drawRect(x, barY, kSegmentWidth, kSegmentHeight);
    }
  }

  snprintf(text, sizeof(text), "LOVE %u", static_cast<unsigned>(pet_.bond));
  const int loveX = sw - kMargin - renderer.getTextWidth(UI_12_FONT_ID, text);
  renderer.drawText(UI_12_FONT_ID, loveX, y, text);
  // The hearts' drawing is centred on the text's capitals and sits 10 px before it, by their ink and not
  // by the bitmap boxes: the art has blank margins that put it 6 px high and 15 px away otherwise.
  // 15 is where UI_12's capitals centre below the row's top (measured off a render); metricsFor() cannot
  // say, as it only knows the Toybox cuts. Once the stats move to a Toybox cut this becomes a lookup.
  constexpr int kCapMid = 15;
  const int capMid = y + kCapMid;
  const BunnyArt::Ink& heart = loveIcon_.ink();
  loveIcon_.draw(renderer, loveX - 10 - (heart.right + 1), capMid - (heart.top + heart.bottom + 1) / 2);

  const int row2 = barY + kSegmentHeight + 16;
  snprintf(text, sizeof(text), "FULLNESS %u", static_cast<unsigned>(pet_.needs.food));
  renderer.drawText(UI_12_FONT_ID, kMargin, row2, text);
  snprintf(text, sizeof(text), "ENERGY %u", static_cast<unsigned>(pet_.needs.energy));
  const int energyW = renderer.getTextWidth(UI_12_FONT_ID, text);
  renderer.drawText(UI_12_FONT_ID, sw - kMargin - energyW, row2, text);
  // Underlined while it can be tapped to put the rabbit to bed.
  if (pet_.needs.energy < 100 && screen_ == Screen::Home) {
    const int lineY = row2 + renderer.getLineHeight(UI_12_FONT_ID);
    renderer.drawLine(sw - kMargin - energyW, lineY, sw - kMargin, lineY);
  }
}

// Feed, pet and play, three equal cells under a rule with dotted dividers.
void BunnyActivity::drawActionBar(const int y) const {
  const int sw = renderer.getScreenWidth();
  const int cell = sw / 3;
  const BunnyArt* icons[] = {&feedIcon_, &talkIcon_, &playIcon_};
  const char* labels[] = {"FEED", "TALK", "PLAY"};

  renderer.fillRect(14, y, sw - 28, 3);
  for (int i = 0; i < 3; ++i) {
    const int cx = cell * i + cell / 2;
    icons[i]->draw(renderer, cx - icons[i]->width() / 2, y + 16);
    const int labelY = y + 16 + icons[i]->height() + 8;
    renderer.drawText(UI_12_FONT_ID, cx - renderer.getTextWidth(UI_12_FONT_ID, labels[i]) / 2, labelY, labels[i]);
  }
  for (int i = 1; i < 3; ++i) {
    for (int dy = y + 16; dy < y + 140; dy += 8) renderer.fillRect(cell * i, dy, 1, 3);
  }
}

// The room with the rabbit on its rug. The mask cuts the rabbit out of the room
// lines behind it, then the art goes on top.
void BunnyActivity::drawRoomAndRabbit(const int roomTop) const {
  const int sw = renderer.getScreenWidth();
  room_.draw(renderer, (sw - room_.width()) / 2, roomTop);
  const int rx = rabbitX();
  const int ry = rabbitY(roomTop);
  rabbitMask_.draw(renderer, rx, ry, false);
  rabbit_.draw(renderer, rx, ry);
}

// A white speech bubble with chamfered corners and a tail toward the rabbit, drawn over the top of
// the room. Bunny's shape. `thought` swaps the tail for a trail of small circles: what the rabbit
// dreams, rather than says.
void BunnyActivity::drawBubble(const int y, const char* text, const bool thought, const int height,
                               const int shiftX) const {
  if (text == nullptr) return;
  constexpr int kWidth = 290;
  constexpr int kCorner = 10;
  constexpr int kTailLeft = 132;
  constexpr int kThoughtTail = 60;  // from the bubble's left edge; the sleep bubble sits right of centre, over the head
  constexpr int kTailRight = 158;
  const int x = (renderer.getScreenWidth() - kWidth) / 2 + shiftX;
  const int b = y + height;

  // White fill in the outline's own chamfered shape. A plain rectangle left white triangles outside the
  // cut corners, which only shows where the bubble sits over dark art, such as the night window.
  const int fillX[] = {x + kCorner,          x + kWidth - kCorner, x + kWidth, x + kWidth,
                       x + kWidth - kCorner, x + kCorner,          x,          x};
  const int fillY[] = {y, y, y + kCorner, b - kCorner, b, b, b - kCorner, y + kCorner};
  renderer.fillPolygon(fillX, fillY, 8, false);
  renderer.drawLine(x + kCorner, y, x + kWidth - kCorner, y);
  renderer.drawLine(x, y + kCorner, x, b - kCorner);
  renderer.drawLine(x + kWidth, y + kCorner, x + kWidth, b - kCorner);
  renderer.drawLine(x, y + kCorner, x + kCorner, y);
  renderer.drawLine(x + kWidth - kCorner, y, x + kWidth, y + kCorner);
  renderer.drawLine(x, b - kCorner, x + kCorner, b);
  renderer.drawLine(x + kWidth, b - kCorner, x + kWidth - kCorner, b);
  if (thought) {
    renderer.drawLine(x + kCorner, b, x + kWidth - kCorner, b);
    // Three circles shrinking away from the bubble toward the rabbit: two rings, then a dot. Each has a white
    // halo, as the trail runs over the busy art and would otherwise get lost in it.
    struct Dot {
      int dx, dy, d;
    };
    constexpr Dot kDots[] = {{kThoughtTail, 4, 12}, {kThoughtTail - 8, 21, 9}, {kThoughtTail - 14, 37, 6}};
    for (const Dot& dot : kDots) {
      renderer.fillRoundedRect(x + dot.dx - 2, b + dot.dy - 2, dot.d + 4, dot.d + 4, (dot.d + 4) / 2, Color::White);
      renderer.fillRoundedRect(x + dot.dx, b + dot.dy, dot.d, dot.d, dot.d / 2, Color::Black);
      if (dot.d >= 8) {
        renderer.fillRoundedRect(x + dot.dx + 2, b + dot.dy + 2, dot.d - 4, dot.d - 4, (dot.d - 4) / 2, Color::White);
      }
    }
  } else {
    renderer.drawLine(x + kCorner, b, x + kTailLeft, b);
    renderer.drawLine(x + kTailRight, b, x + kWidth - kCorner, b);
    renderer.drawLine(x + kTailLeft, b, x + (kTailLeft + kTailRight) / 2, b + 20);
    renderer.drawLine(x + (kTailLeft + kTailRight) / 2, b + 20, x + kTailRight, b);
  }

  UITheme::drawCenteredWrappedText(renderer, Rect{x + 10, y + 6, kWidth - 20, height - 12}, UI_10_FONT_ID, text, 2);
}

void BunnyActivity::renderHome() {
  drawStats(bodyTop());
  drawRoomAndRabbit(roomY());
  drawBubble(bubbleY(), message_);
  drawActionBar(actionBarY());
  drawDay();
}

// "DAY n" centred under the action bar, on the screens that have one.
void BunnyActivity::drawDay() const {
  char day[40];
  // The date follows the day count when the clock has been set; an unset one would print a wrong date.
  const time_t now = time(nullptr);
  struct tm local{};
  if (clockfloor::trusted(static_cast<int64_t>(now)) && localtime_r(&now, &local) != nullptr) {
    snprintf(day, sizeof(day), "DAY %u  %04d-%02d-%02d", static_cast<unsigned>(pet_.day), local.tm_year + 1900,
             local.tm_mon + 1, local.tm_mday);
  } else {
    snprintf(day, sizeof(day), "DAY %u", static_cast<unsigned>(pet_.day));
  }
  renderer.drawText(UI_10_FONT_ID, (renderer.getScreenWidth() - renderer.getTextWidth(UI_10_FONT_ID, day)) / 2,
                    actionBarY() + 146, day);
}

// One outlined row per switch, the way the other Toybox apps list settings: the name and what it
// does on the left, the state as a chip on the right (filled when on).
void BunnyActivity::drawSettings() const {
  const int sw = renderer.getScreenWidth();
  int row = 0;
  for (const SettingsRowInfo& info : kSettingsRows) {
    if (info.soundSwitch && !sound_.available()) continue;
    const bool on = info.soundSwitch ? settings_.sound : settings_.animation;
    const int y = settingsRowY(row++);
    renderer.drawRect(kMargin, y, sw - 2 * kMargin, kSettingsRowHeight, 2, true);

    const int labelH = toybox::kUiCut.inkHeight;
    const int captionH = toybox::kTileCut.inkHeight;
    const int block = labelH + 10 + captionH;
    const int top = y + (kSettingsRowHeight - block) / 2;
    toybox::drawCapsCentered(renderer, toybox::kUiFontId, kMargin + kSettingsRowPad, top, labelH, info.label, true);
    toybox::drawCapsCentered(renderer, toybox::kTileFontId, kMargin + kSettingsRowPad, top + labelH + 10, captionH,
                             info.caption, true);

    const int chipX = sw - kMargin - kSettingsRowPad - kChipWidth;
    const int chipY = y + (kSettingsRowHeight - kChipHeight) / 2;
    const char* text = on ? "ON" : "OFF";
    if (on) {
      renderer.fillRect(chipX, chipY, kChipWidth, kChipHeight, true);
    } else {
      renderer.drawRect(chipX, chipY, kChipWidth, kChipHeight, 2, true);
    }
    toybox::drawCapsCentered(renderer, toybox::kUiFontId,
                             chipX + (kChipWidth - renderer.getTextWidth(toybox::kUiFontId, text)) / 2, chipY,
                             kChipHeight, text, !on);
  }
}

void BunnyActivity::renderEgg() {
  const int sw = renderer.getScreenWidth();
  const bool opened = screen_ == Screen::Hatched;
  const int top = bodyTop() + 24;

  renderer.drawCenteredText(UI_12_FONT_ID, top, opened ? "WELCOME, LITTLE ONE!" : "A NEW FRIEND IS HERE");
  renderer.drawCenteredText(UI_10_FONT_ID, top + 34,
                            opened ? "OUR DAYS TOGETHER BEGIN NOW" : "SOMETHING WARM IS WAITING INSIDE");

  // One dot per tap, filled as they land.
  for (uint8_t i = 0; i < kHatchTaps; ++i) {
    const int x = sw / 2 - 22 + i * 22;
    const bool filled = opened || i < eggTaps_;
    for (int dy = -6; dy <= 6; ++dy) {
      for (int dx = -6; dx <= 6; ++dx) {
        const int d = dx * dx + dy * dy;
        if (filled ? d <= 36 : (d <= 36 && d >= 20)) renderer.drawPixel(x + dx, top + 84 + dy);
      }
    }
  }

  const int eggCenterY = top + 250;
  nest_.draw(renderer, (sw - nest_.width()) / 2, eggCenterY + 80 - nest_.height() / 2);
  const int ex = (sw - rabbit_.width()) / 2;
  const int ey = eggCenterY - rabbit_.height() / 2;
  rabbitMask_.draw(renderer, ex, ey, false);
  rabbit_.draw(renderer, ex, ey);

  const char* status = "TAP THE EGG GENTLY";
  const char* hint = "THREE TAPS TO WELCOME IT";
  if (opened) {
    status = "HELLO, LITTLE ONE!";
    hint = "YOUR FIRST DAY STARTS NOW";
  } else if (eggTaps_ >= 2) {
    status = "TWO LITTLE EARS!";
    hint = "ONE MORE GENTLE TAP";
  } else if (eggTaps_ >= 1) {
    status = "A TINY CRACK APPEARED!";
    hint = "IT CAN HEAR YOU NOW";
  }
  const int boxY = top + 440;
  renderer.drawRect(40, boxY, sw - 80, 100);
  renderer.drawRect(43, boxY + 3, sw - 86, 94);
  renderer.drawCenteredText(UI_12_FONT_ID, boxY + 24, status);
  renderer.drawCenteredText(UI_10_FONT_ID, boxY + 62, hint);
  renderer.drawCenteredText(UI_10_FONT_ID, boxY + 130,
                            opened ? "HATCHLING  GROWTH 10  LOVE 18" : "BE GENTLE. A FRIEND IS GROWING.");
}

void BunnyActivity::renderChoose() {
  const int sw = renderer.getScreenWidth();
  const int top = bodyTop();
  renderer.drawCenteredText(UI_12_FONT_ID, top + 8, "CHOOSE OUR NEXT ADVENTURE");
  renderer.drawCenteredText(UI_10_FONT_ID, top + 44, "ONE LAST MOMENT TOGETHER");

  for (int i = 0; i < static_cast<int>(sizeof(kPaths) / sizeof(kPaths[0])); ++i) {
    const int y = top + 90 + i * (kPathHeight + kPathGap);
    renderer.drawRect(45, y, sw - 90, kPathHeight);
    renderer.drawRect(48, y + 3, sw - 96, kPathHeight - 6);
    renderer.drawCenteredText(UI_12_FONT_ID, y + 26, kPaths[i].title);
    renderer.drawCenteredText(UI_10_FONT_ID, y + 66, kPaths[i].name);
  }
  renderer.drawCenteredText(UI_10_FONT_ID, top + 90 + 3 * (kPathHeight + kPathGap) + 8,
                            "THIS CHOICE SHAPES THE YOUTH STAGE");
}

void BunnyActivity::renderEvolved() {
  const int f = evolutionFrame_;
  renderer.drawCenteredText(f == 0 ? UI_10_FONT_ID : UI_12_FONT_ID, 110, petEvolutionTitle(pet_, f));

  bunnyscene::sparkle(renderer, 72, 215, 14);
  bunnyscene::sparkle(renderer, 401, 248, 10);
  bunnyscene::sparkle(renderer, 91, 552, 9);
  bunnyscene::sparkle(renderer, 389, 581, 15);
  bunnyscene::sparkle(renderer, 405, 151, 6);

  if (f == 1) {
    drawSprite2x(240, 398, true);
    // Rays around the silhouette.
    renderer.drawLine(25, 398, 92, 398);
    renderer.drawLine(388, 398, 455, 398);
    renderer.drawLine(73, 288, 121, 318);
    renderer.drawLine(359, 318, 407, 288);
    renderer.drawLine(70, 518, 123, 481);
    renderer.drawLine(357, 481, 410, 518);
  } else {
    drawSprite2x(240, 398, false);
  }
  renderer.drawCenteredText(UI_10_FONT_ID, 650, petEvolutionCaption(pet_, f));
}

void BunnyActivity::renderCelebrate() {
  const int sw = renderer.getScreenWidth();
  const int top = bodyTop();
  renderer.drawCenteredText(UI_10_FONT_ID, top, "A LITTLE CELEBRATION");
  char days[8];
  snprintf(days, sizeof(days), "%u", static_cast<unsigned>(celebrationDays_));
  renderer.drawCenteredText(NOTOSANS_18_FONT_ID, top + 30, days);
  renderer.drawCenteredText(UI_12_FONT_ID, top + 82, "DAYS TOGETHER");

  drawSprite2x(240, celebrationFrame_ == 0 ? 435 : 430, false);

  const int hearts[4][2] = {{78, 332}, {402, 318}, {111, 513}, {382, 525}};
  for (const auto& h : hearts) loveIcon_.draw(renderer, h[0] - loveIcon_.width() / 2, h[1] - loveIcon_.height() / 2);
  bunnyscene::sparkle(renderer, 66, 232, 9);
  bunnyscene::sparkle(renderer, 415, 244, 12);
  bunnyscene::sparkle(renderer, 68, 586, 7);
  bunnyscene::sparkle(renderer, 414, 590, 9);

  renderer.fillRect(30, 674, sw - 60, 68);
  const char* message = celebrationFrame_ == 0 ? "LOOK HOW FAR WE'VE COME!" : "THANK YOU FOR CARING FOR ME!";
  renderer.drawCenteredText(UI_12_FONT_ID, 674 + (68 - renderer.getLineHeight(UI_12_FONT_ID)) / 2, message, false);
  renderer.drawCenteredText(UI_10_FONT_ID, 754, "EVERY DAY TOGETHER MATTERS.");
}

void BunnyActivity::drawOutingCharacter(const int centerX, const bool bag, const bool souvenir,
                                        const bool faceRight) const {
  const int cy = roomY() + 199;
  if (bag) bunnyscene::bag(renderer, faceRight ? centerX - 105 : centerX + 47, cy - 80);
  const int x = centerX - rabbit_.width() / 2;
  const int y = cy - rabbit_.height() / 2;
  rabbitMask_.draw(renderer, x, y, false, faceRight);
  rabbit_.draw(renderer, x, y, true, faceRight);
  if (souvenir) bunnyscene::souvenir(renderer, pet_.branch, centerX + 72, cy + 20);
}

void BunnyActivity::renderOuting() {
  const int sw = renderer.getScreenWidth();
  const int roomTop = roomY();
  drawStats(bodyTop());
  room_.draw(renderer, (sw - room_.width()) / 2, roomTop);

  switch (outing_.phase) {
    case PetOutingPhase::Packing:
      drawOutingCharacter(230, true, false, false);
      break;
    case PetOutingPhase::Leaving:
      bunnyscene::footprints(renderer, roomTop, false);
      drawOutingCharacter(392, true, false, true);
      bunnyscene::motionLines(renderer, roomTop);
      break;
    case PetOutingPhase::Away:
      bunnyscene::footprints(renderer, roomTop, false);
      bunnyscene::birds(renderer, roomTop);
      break;
    case PetOutingPhase::Returning:
      bunnyscene::footprints(renderer, roomTop, true);
      drawOutingCharacter(385, true, true, false);
      break;
    case PetOutingPhase::Reunion:
      drawOutingCharacter(235, false, true, false);
      bunnyscene::sparkle(renderer, 75, roomTop + 119, 8);
      bunnyscene::sparkle(renderer, 402, roomTop + 98, 7);
      drawBubble(bubbleY(), message_);
      break;
    case PetOutingPhase::Home:
    default:
      break;
  }

  const int barY = actionBarY();
  if (outing_.phase == PetOutingPhase::Away) {
    // How long until it is back, in the empty space the speech bubble uses at home.
    const uint32_t left = pet_outing_plan_remaining_seconds(plan_, static_cast<uint32_t>(time(nullptr)));
    char text[32];
    if (left >= 3600U) {
      snprintf(text, sizeof(text), "BACK IN %u H %02u MIN", static_cast<unsigned>(left / 3600U),
               static_cast<unsigned>(left % 3600U / 60U));
    } else {
      snprintf(text, sizeof(text), "BACK IN %u MIN", static_cast<unsigned>((left + 59U) / 60U));
    }
    renderer.drawCenteredText(UI_12_FONT_ID, bodyTop() + 90, text);

    // One wide cell: CALL HER HOME.
    renderer.fillRect(14, barY, sw - 28, 3);
    talkIcon_.draw(renderer, (sw - talkIcon_.width()) / 2, barY + 16);
    const char* label = "CALL HER HOME";
    renderer.drawText(UI_12_FONT_ID, (sw - renderer.getTextWidth(UI_12_FONT_ID, label)) / 2,
                      barY + 16 + talkIcon_.height() + 8, label);
  } else {
    drawActionBar(barY);
  }
  drawDay();
}

void BunnyActivity::renderSleep() {
  const int sw = renderer.getScreenWidth();
  const int top = bodyTop();
  renderer.drawCenteredText(UI_12_FONT_ID, top + 4, "SLEEPING PEACEFULLY");

  char energy[24];
  snprintf(energy, sizeof(energy), "ENERGY %u / 100", static_cast<unsigned>(pet_.needs.energy));
  renderer.drawCenteredText(UI_10_FONT_ID, top + 40, energy);
  renderer.drawRect(40, top + 70, sw - 80, 18);
  const int fill = (sw - 86) * pet_.needs.energy / 100;
  if (fill > 0) renderer.fillRect(43, top + 73, fill, 12);

  nest_.draw(renderer, (sw - nest_.width()) / 2, nestY());
  // What it is dreaming, in a thought bubble over the rabbit's head. It covers part of the window but
  // sits right of centre, so the moon stays visible, and its trail points down to the head.
  // 44 centres its lower edge in the clear band between the nest art's window sill and sideboard top
  // lines (rows 94 to 115), so it does not line up with either by accident.
  drawBubble(nestY() + 44, dream_, true, 60, 45);

  const int y = wakeButtonY();
  renderer.fillRect(35, y, sw - 70, 76);
  renderer.drawCenteredText(UI_12_FONT_ID, y + (76 - renderer.getLineHeight(UI_12_FONT_ID)) / 2, "WAKE UP", false);
  renderer.drawCenteredText(UI_10_FONT_ID, y + 92, "RESTORES 6% ENERGY PER MINUTE");
}

void BunnyActivity::render(RenderLock&& lock) {
  const int sw = renderer.getScreenWidth();
  const int sh = renderer.getScreenHeight();

  renderer.clearScreen();
  fui::GfxRendererTarget target = toybox::makeTarget(renderer);
  const fui::InputSnapshot noInput{};
  toybox::Frame frame(target, target.deviceContext(), noInput, interactions_);
  toybox::Screen screen(frame);
  fui::HeaderProps header;
  header.title = screen_ == Screen::Settings ? "SETTINGS" : petStageLabel(pet_);
  header.borderEdges = fui::EdgesNone;
  // The gear opens the settings from Home.
  if (screen_ == Screen::Home) {
    header.trailingIcon = fui::bitmapFromIcon(icon_go_settings_32);
    header.trailingAction = kActionSettings;
    header.trailingStyles = toybox::bandOutlineStyles();
    header.trailingRadius = toybox::kPillRadius / 2;
  }
  toybox::headerBand(screen, header);

  const bool needsArt = screen_ != Screen::Choose && screen_ != Screen::Settings;
  if (needsArt && !artOk_) {
    // Placeholder text until the i18n keys exist.
    UITheme::drawCenteredWrappedText(renderer, Rect{0, bodyTop(), sw, sh - bodyTop()}, UI_12_FONT_ID,
                                     "Copy the bunny art to /.crosspoint/bunny/ on the SD card.", 4);
    // Drawing is done; the panel refresh takes ~700ms and touches no Bunny state.
    lock.unlock();
    renderer.displayBuffer();
    return;
  }

  switch (screen_) {
    case Screen::Home:
      renderHome();
      break;
    case Screen::Egg:
    case Screen::Hatched:
      renderEgg();
      break;
    case Screen::Choose:
      renderChoose();
      break;
    case Screen::Evolved:
      renderEvolved();
      break;
    case Screen::Settings:
      drawSettings();
      break;
    case Screen::Sleep:
      renderSleep();
      break;
    case Screen::Outing:
      renderOuting();
      break;
    case Screen::Celebrate:
      renderCelebrate();
      break;
  }
  lock.unlock();  // as above
  renderer.displayBuffer();
}
