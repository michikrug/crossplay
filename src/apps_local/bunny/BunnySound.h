#pragma once

#include "PetSound.h"
#include "ToneSequencer.h"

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
  void play(BunnySoundId id, uint8_t variant = 0);
  void play(const PetSoundCue& cue) {
    if (cue.audible()) play(cue.id, cue.variant);
  }
  // Call every loop().
  void update();
  void end();

 private:
  ToneSequencer sequencer_;
  bool available_ = false;
  bool enabled_ = false;
};
