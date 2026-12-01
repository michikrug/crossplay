#include "BunnySound.h"

#include <Arduino.h>

// The SDK's Buzzer lib is linked only where the env lists it (the Sticky). Without
// it every call below does nothing, which is also what a board with no buzzer wants.
#if __has_include(<Buzzer.h>)
#include <Buzzer.h>
#define BUNNY_HAS_BUZZER 1
#endif

namespace {

// Notes from Sticky Bunny's sticky_buzzer.cpp (MIT); its per-note volume has no
// counterpart in the SDK's tone().
constexpr ToneNote kHatch[] = {{784, 110, 70}, {988, 130, 70}, {1319, 260, 0}};
constexpr ToneNote kEat[] = {{1568, 35, 25}, {1175, 55, 45}, {1568, 35, 25}, {1175, 70, 0}};
constexpr ToneNote kCooShy[] = {{1047, 55, 40}, {1175, 90, 0}};
constexpr ToneNote kCooWarm[] = {{784, 65, 40}, {988, 75, 40}, {1175, 120, 0}};
constexpr ToneNote kPlay[] = {{988, 50, 30}, {1319, 55, 30}, {1568, 70, 30}, {1319, 100, 0}};
constexpr ToneNote kPlayTired[] = {{988, 65, 40}, {784, 90, 45}, {659, 130, 0}};
constexpr ToneNote kVoiceShy[] = {{1175, 55, 35}, {1319, 75, 0}};
constexpr ToneNote kVoiceWarm[] = {{988, 55, 30}, {1175, 65, 30}, {1319, 90, 0}};
constexpr ToneNote kVoiceClose[] = {{988, 55, 30}, {1319, 65, 30}, {1568, 95, 0}};
constexpr ToneNote kVoiceHungry[] = {{784, 90, 55}, {988, 70, 45}, {784, 120, 0}};
constexpr ToneNote kVoiceTired[] = {{784, 100, 55}, {659, 150, 0}};
constexpr ToneNote kVoiceSad[] = {{784, 85, 55}, {698, 110, 55}, {587, 160, 0}};
constexpr ToneNote kVoiceFoodie[] = {{1175, 45, 25}, {1568, 55, 35}, {1319, 85, 0}};
constexpr ToneNote kVoiceAffectionate[] = {{784, 70, 35}, {988, 90, 35}, {1175, 130, 0}};
constexpr ToneNote kVoiceActive[] = {{1175, 40, 25}, {1568, 45, 25}, {1760, 55, 25}, {1568, 75, 0}};
constexpr ToneNote kSleep[] = {{988, 100, 55}, {784, 120, 55}, {659, 180, 0}};
constexpr ToneNote kWake[] = {{659, 75, 45}, {988, 90, 45}, {1319, 140, 0}};

struct Pattern {
  const ToneNote* notes;
  size_t count;
};

template <size_t N>
constexpr Pattern pattern(const ToneNote (&notes)[N]) {
  return {notes, N};
}

Pattern patternFor(const BunnySoundId id) {
  switch (id) {
    case BunnySoundId::Hatch:
      return pattern(kHatch);
    case BunnySoundId::Eat:
      return pattern(kEat);
    case BunnySoundId::CooShy:
      return pattern(kCooShy);
    case BunnySoundId::CooWarm:
      return pattern(kCooWarm);
    case BunnySoundId::Play:
      return pattern(kPlay);
    case BunnySoundId::PlayTired:
      return pattern(kPlayTired);
    case BunnySoundId::VoiceShy:
      return pattern(kVoiceShy);
    case BunnySoundId::VoiceWarm:
      return pattern(kVoiceWarm);
    case BunnySoundId::VoiceClose:
      return pattern(kVoiceClose);
    case BunnySoundId::VoiceHungry:
      return pattern(kVoiceHungry);
    case BunnySoundId::VoiceTired:
      return pattern(kVoiceTired);
    case BunnySoundId::VoiceSad:
      return pattern(kVoiceSad);
    case BunnySoundId::VoiceFoodie:
      return pattern(kVoiceFoodie);
    case BunnySoundId::VoiceAffectionate:
      return pattern(kVoiceAffectionate);
    case BunnySoundId::VoiceActive:
      return pattern(kVoiceActive);
    case BunnySoundId::Sleep:
      return pattern(kSleep);
    case BunnySoundId::Wake:
      return pattern(kWake);
    case BunnySoundId::None:
    default:
      return {nullptr, 0};
  }
}

#ifdef BUNNY_HAS_BUZZER
Buzzer buzzer;
void startTone(const uint32_t hz) { buzzer.tone(hz, 0); }
void stopTone() { buzzer.noTone(); }
#else
void startTone(uint32_t) {}
void stopTone() {}
#endif

}  // namespace

BunnySound::BunnySound() : sequencer_(startTone, stopTone) {}

bool BunnySound::begin() {
#ifdef BUNNY_HAS_BUZZER
  available_ = buzzer.begin();
#endif
  return available_;
}

void BunnySound::play(const BunnySoundId id, const uint8_t variant) {
  if (!available_ || !enabled_) return;
  const Pattern p = patternFor(id);
  sequencer_.play(p.notes, p.count, millis(), variant);
}

void BunnySound::update() { sequencer_.update(millis()); }

void BunnySound::end() {
  sequencer_.stop();
#ifdef BUNNY_HAS_BUZZER
  if (available_) buzzer.end();
#endif
  available_ = false;
}
