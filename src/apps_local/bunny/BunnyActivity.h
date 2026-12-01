#pragma once

// A virtual rabbit to look after. Ported from reTerminal Sticky Bunny (MIT,
// https://github.com/limengdu/reTerminal_Sticky_Bunny); see its LICENSE.
//
// Pet state advances by wall-clock difference on open (no RTC wake-ups), so the
// model in PetCore is plain logic with no hardware calls.

#include <memory>

#include "../../activities/Activity.h"
#include "BunnyArt.h"
#include "PetArt.h"
#include "PetCore.h"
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
  // Brings the pet up to `now`. `offline` marks the gap since the app was last
  // open, as opposed to minutes the pet was being watched.
  void advance(bool offline);
  void persist();
  void catchUp(bool offline);

  // Loads the rabbit art for the pet's current stage, mood and pose.
  bool loadRabbit();

  // Screen rows shared by render() and the tap handler, so a cell is where it is drawn.
  int roomY() const;
  int actionBarY() const;

  // One of the three cells was tapped: apply the care and show its pose for a moment.
  void care(int cell);

  void drawStats(int y) const;
  void drawActionBar(int y) const;

  PetCoreState pet_;
  PetStore store_;
  BunnyArt room_, rabbit_, rabbitMask_, feedIcon_, petIcon_, playIcon_, loveIcon_;
  bool artOk_ = false;
  PetPose pose_ = PetPose::Idle;
  unsigned long poseUntilMs_ = 0;
};
