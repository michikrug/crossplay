#pragma once

// A virtual rabbit to look after. Ported from reTerminal Sticky Bunny (MIT, Copyright (c) 2026 limengdu,
// https://github.com/limengdu/reTerminal_Sticky_Bunny). Its licence and the notices for what it adapts
// are in third_party/ beside this file; see also THIRD-PARTY-NOTICES.md.
//
// Pet state advances by wall-clock difference on open (no RTC wake-ups), so the
// model in PetCore is plain logic with no hardware calls.

#include <memory>

#include "../../activities/Activity.h"
#include "../ui/ToyboxScreen.h"
#include "BunnyArt.h"
#include "BunnySound.h"
#include "PetArt.h"
#include "PetCore.h"
#include "PetDialogue.h"
#include "PetIdle.h"
#include "PetOuting.h"
#include "PetSettings.h"
#include "PetStore.h"

class BunnyActivity final : public Activity {
 public:
  BunnyActivity(GfxRenderer& renderer, MappedInputManager& mappedInput) : Activity("Bunny", renderer, mappedInput) {}
  ~BunnyActivity() override = default;

  static std::unique_ptr<Activity> create(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void loop() override;
  void onExit() override;
  void render(RenderLock&&) override;

 private:
  enum class Screen : uint8_t {
    Home,
    Egg,        // tap it three times
    Hatched,    // the open egg, for a moment
    Choose,     // which path the rabbit takes into youth
    Evolved,    // the new stage, for a moment
    Sleep,      // resting; energy comes back by the minute
    Outing,     // out for a walk, or just back from one
    Celebrate,  // a care-streak milestone
    Settings,   // sound and animation, opened from the header gear
  };

  // Brings the pet up to `now`. `offline` marks the gap since the app was last
  // open, as opposed to minutes the pet was being watched.
  void advance(bool offline);
  void persist();
  void catchUp(bool offline);

  // Each screen holds only the art it shows; switching screens swaps it.
  bool loadRabbit();
  bool loadHomeArt();
  bool loadEggArt();
  void showHome();

  // Screen rows shared by render() and the tap handler, so a cell is where it is drawn.
  int bodyTop() const;
  int roomY() const;
  int actionBarY() const;

  // Picks a line for the situation into message_ (a string in the dialogue table).
  void say(PetDialogueContext context);
  // Toggles sleep. Going to bed shows the sleep screen; waking shows home.
  void rest();
  void sayHome();
  // The local hour 0 to 23, or -1 if the clock was never set.
  int localHour() const;
  bool loadSleepArt();
  int energyRowY() const;
  int wakeButtonY() const;
  // Tapping the rabbit pets it; the TALK button makes it speak and changes no stats.
  // Once a day the rabbit may go out for a few hours. True when it took over the screen.
  bool reconcileOuting(bool initial);
  void startOutingScreen();
  // Away counts as asleep, so the time out is gentle on its needs; coming home wakes it.
  void beginAway();
  void finishOuting();
  void drawOutingCharacter(int centerX, bool bag, bool souvenir, bool faceRight) const;
  void renderOuting();
  void care(int cell);
  void talk();
  // Needs drift while the app is open, once a minute, as they do in Bunny.
  void minuteTick();
  void startCelebration();
  // The pet's art for a pose, for the scenes that show a form other than the one on the home screen.
  bool loadSpriteFor(const PetCoreState& who, PetPose pose);
  // The loaded sprite at twice its size, centred on (cx, cy); `silhouette` fills it solid black.
  void drawSprite2x(int cx, int cy, bool silhouette) const;
  void renderCelebrate();
  // Zero energy: feeding, talking and playing are refused with a line and a sigh.
  void tooTired();
  int rabbitX() const;
  int rabbitY(int roomTop) const;
  bool onRabbit(int x, int y) const;
  // A short blink, ear twitch, look around or stretch now and then, while idle.
  void runIdleAnimation();
  int bubbleY() const;
  void drawDay() const;
  void toggleSwitch(bool soundSwitch);
  void openSettings();
  void closeSettings();
  void settingsTapped(int x, int y);
  void drawSettings() const;
  void tapEgg();
  void chooseTapped(int y);
  // Settles what is due after growth: a personality question, or growing up.
  void checkLifecycle();
  void grow();

  void renderHome();
  void renderEgg();
  void renderChoose();
  void renderEvolved();
  void renderSleep();
  void drawBubble(int y, const char* text, bool thought = false, int height = 72, int shiftX = 0) const;
  int nestY() const;
  void drawStats(int y) const;
  void drawActionBar(int y) const;
  void drawRoomAndRabbit(int roomTop) const;

  PetCoreState pet_;
  PetStore store_;
  BunnyArt room_, nest_, rabbit_, rabbitMask_, feedIcon_, talkIcon_, playIcon_, loveIcon_;
  bool artOk_ = false;
  toybox::Interactions interactions_;  // the header band registers its controls here
  Screen screen_ = Screen::Home;
  PetPose pose_ = PetPose::Idle;
  const char* message_ = nullptr;
  const char* greeting_ = nullptr;
  const char* dream_ =
      nullptr;  // what it dreams while asleep, changing each minute  // shown once, on the first look of a new day
  bool sleepFrame_ = false;
  PetCoreState oldPet_;  // the form before growing up, for the first evolution frame
  uint8_t evolutionFrame_ = 0;
  uint16_t pendingMilestone_ = 0;  // earned by the last care; shown once its pose ends
  uint16_t celebrationDays_ = 0;
  uint8_t celebrationFrame_ = 0;
  unsigned long nextMinuteMs_ = 0;
  PetOutingPlan plan_;
  PetOutingSession outing_;
  unsigned long nextOutingCheckMs_ = 0;
  unsigned long nextAwayRedrawMs_ = 0;
  BunnySettings settings_;
  BunnySound sound_;
  PetNeedAlerts alerts_;
  bool idleActive_ = false;
  bool talkActive_ = false;
  unsigned long talkUntilMs_ = 0;
  PetIdleFrame idleFrame_ = PetIdleFrame::Normal;
  PetIdleAction lastIdle_[2] = {PetIdleAction::None, PetIdleAction::None};
  unsigned long nextIdleMs_ = 0;
  unsigned long idleUntilMs_ = 0;
  uint8_t eggTaps_ = 0;
  unsigned long untilMs_ = 0;  // when the timed pose or screen ends
};
