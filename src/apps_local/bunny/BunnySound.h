#pragma once

#include "ToneSequencer.h"

enum class BunnySoundId : uint8_t {
  Hatch,
  Eat,
  CooShy,
  CooWarm,
  Play,
  PlayTired,
  Hungry,
  Tired,
  VoiceShy,
  VoiceWarm,
  VoiceClose
};

// The rabbit's voice on the board's passive buzzer. Off unless enabled, and a
// silent no-op on boards without one (the SDK links stub bodies there, and the
// simulator does not link the lib at all).
class BunnySound {
 public:
  BunnySound();
  // Attaches the buzzer. False when this board has none.
  bool begin();
  bool available() const { return available_; }
  void setEnabled(const bool on) { enabled_ = on; }
  void play(BunnySoundId id);
  // Call every loop().
  void update();
  void end();

 private:
  ToneSequencer sequencer_;
  bool available_ = false;
  bool enabled_ = false;
};
