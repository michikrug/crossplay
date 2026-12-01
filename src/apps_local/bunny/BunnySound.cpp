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
constexpr ToneNote kHungry[] = {{784, 90, 55}, {988, 70, 45}, {784, 120, 0}};
constexpr ToneNote kTired[] = {{784, 100, 55}, {659, 150, 0}};
constexpr ToneNote kVoiceShy[] = {{1175, 55, 35}, {1319, 75, 0}};
constexpr ToneNote kVoiceWarm[] = {{988, 55, 30}, {1175, 65, 30}, {1319, 90, 0}};
constexpr ToneNote kVoiceClose[] = {{988, 55, 30}, {1319, 65, 30}, {1568, 95, 0}};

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

void BunnySound::play(const BunnySoundId id) {
  if (!available_ || !enabled_) return;
  switch (id) {
    case BunnySoundId::Hatch:
      sequencer_.play(kHatch, sizeof(kHatch) / sizeof(kHatch[0]), millis());
      break;
    case BunnySoundId::Eat:
      sequencer_.play(kEat, sizeof(kEat) / sizeof(kEat[0]), millis());
      break;
    case BunnySoundId::CooShy:
      sequencer_.play(kCooShy, sizeof(kCooShy) / sizeof(kCooShy[0]), millis());
      break;
    case BunnySoundId::CooWarm:
      sequencer_.play(kCooWarm, sizeof(kCooWarm) / sizeof(kCooWarm[0]), millis());
      break;
    case BunnySoundId::Play:
      sequencer_.play(kPlay, sizeof(kPlay) / sizeof(kPlay[0]), millis());
      break;
    case BunnySoundId::PlayTired:
      sequencer_.play(kPlayTired, sizeof(kPlayTired) / sizeof(kPlayTired[0]), millis());
      break;
    case BunnySoundId::Hungry:
      sequencer_.play(kHungry, sizeof(kHungry) / sizeof(kHungry[0]), millis());
      break;
    case BunnySoundId::Tired:
      sequencer_.play(kTired, sizeof(kTired) / sizeof(kTired[0]), millis());
      break;
    case BunnySoundId::VoiceShy:
      sequencer_.play(kVoiceShy, sizeof(kVoiceShy) / sizeof(kVoiceShy[0]), millis());
      break;
    case BunnySoundId::VoiceWarm:
      sequencer_.play(kVoiceWarm, sizeof(kVoiceWarm) / sizeof(kVoiceWarm[0]), millis());
      break;
    case BunnySoundId::VoiceClose:
      sequencer_.play(kVoiceClose, sizeof(kVoiceClose) / sizeof(kVoiceClose[0]), millis());
      break;
  }
}

void BunnySound::update() { sequencer_.update(millis()); }

void BunnySound::end() {
  sequencer_.stop();
#ifdef BUNNY_HAS_BUZZER
  if (available_) buzzer.end();
#endif
  available_ = false;
}
