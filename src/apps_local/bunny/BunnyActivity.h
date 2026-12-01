#pragma once

// A virtual rabbit to look after. Ported from reTerminal Sticky Bunny (MIT,
// https://github.com/limengdu/reTerminal_Sticky_Bunny); see its LICENSE.
//
// Pet state advances by wall-clock difference on open (no RTC wake-ups), so it
// is plain logic with no hardware calls.

#include <memory>

#include "../../activities/Activity.h"
#include "BunnyArt.h"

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
  BunnyArt room_, idle_, idleMask_;
  bool artOk_ = false;
};
