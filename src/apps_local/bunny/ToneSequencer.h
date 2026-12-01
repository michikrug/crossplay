#pragma once

// Plays a list of notes without blocking: update() is called from the activity's
// loop and starts or stops the tone as each note's time comes. The hardware is two
// function pointers so the timing is host-tested with a fake.

#include <cstddef>
#include <cstdint>

struct ToneNote {
  uint16_t freqHz;
  uint16_t durationMs;
  uint16_t gapMs;  // silence after the note
};

class ToneSequencer {
 public:
  using StartFn = void (*)(uint32_t freqHz);
  using StopFn = void (*)();

  ToneSequencer(const StartFn start, const StopFn stop) : start_(start), stop_(stop) {}

  // Starts the first note now, replacing whatever was playing. `variant` 1 raises every
  // note by 6% and 2 lowers it by 6%, so a repeated cue does not sound identical.
  void play(const ToneNote* notes, const size_t count, const uint32_t nowMs, const uint8_t variant = 0) {
    stop();
    if (notes == nullptr || count == 0) return;
    variant_ = variant % 3;
    notes_ = notes;
    count_ = count;
    index_ = 0;
    playing_ = true;
    startNote(nowMs);
  }

  void update(const uint32_t nowMs) {
    if (!playing_ || !reached(nowMs)) return;
    if (inNote_) {
      stop_();
      inNote_ = false;
      if (notes_[index_].gapMs > 0) {
        deadline_ = nowMs + notes_[index_].gapMs;
        return;
      }
    }
    if (++index_ >= count_) {
      playing_ = false;
      return;
    }
    startNote(nowMs);
  }

  void stop() {
    if (inNote_) stop_();
    inNote_ = false;
    playing_ = false;
  }

  bool playing() const { return playing_; }

 private:
  void startNote(const uint32_t nowMs) {
    start_(scaled(notes_[index_].freqHz));
    inNote_ = true;
    deadline_ = nowMs + notes_[index_].durationMs;
  }
  uint32_t scaled(const uint32_t freqHz) const {
    return variant_ == 1 ? freqHz * 106U / 100U : variant_ == 2 ? freqHz * 94U / 100U : freqHz;
  }
  // The millisecond counter wraps; a signed difference keeps the compare right.
  bool reached(const uint32_t nowMs) const { return static_cast<int32_t>(nowMs - deadline_) >= 0; }

  StartFn start_;
  StopFn stop_;
  const ToneNote* notes_ = nullptr;
  size_t count_ = 0;
  size_t index_ = 0;
  uint8_t variant_ = 0;
  uint32_t deadline_ = 0;
  bool playing_ = false;
  bool inNote_ = false;
};
