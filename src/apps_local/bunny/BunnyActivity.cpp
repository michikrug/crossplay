#include "BunnyActivity.h"

#include <GfxRenderer.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <ctime>

#include "../../components/UITheme.h"
#include "../Shelf.h"
#include "PetArt.h"
#include "PetTime.h"
#include "fontIds.h"

namespace {

constexpr int kMargin = 24;
constexpr int kGrowthSegments = 6;
constexpr int kSegmentWidth = 39;
constexpr int kSegmentGap = 4;
constexpr int kSegmentHeight = 6;

// "hatchling" -> "HATCHLING", plus the personality once it has one.
void stageLabel(const PetCoreState& pet, char (&out)[32]) {
  const char* branch = pet.branch == PetPersonalityBranch::Undecided ? "" : pet_core_personality_name(pet.branch);
  snprintf(out, sizeof(out), "%s%s%s", pet_core_stage_name(pet.stage), *branch ? " " : "", branch);
  for (char* c = out; *c; ++c) *c = static_cast<char>(toupper(static_cast<unsigned char>(*c)));
}

}  // namespace

std::unique_ptr<Activity> BunnyActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return makeUniqueNoThrow<BunnyActivity>(renderer, mappedInput);
}

void BunnyActivity::catchUp(const bool offline) {
  const int64_t now = static_cast<int64_t>(time(nullptr));
  pet_core_apply_environment(pet_, petEnvironment(now, offline), pet_core_production_profile());
  // Saved with 0 when the clock is untrusted: the stamp is only a diagnostic.
  store_.save(pet_, clockfloor::trusted(now) ? static_cast<uint32_t>(now) : 0U);
  LOG_INF("BNY", "stage=%s food=%u joy=%u energy=%u growth=%u age=%um", pet_core_stage_name(pet_.stage),
          pet_.needs.food, pet_.needs.joy, pet_.needs.energy, pet_.growth, static_cast<unsigned>(pet_.age_minutes));
}

bool BunnyActivity::loadRabbit() {
  char name[40];
  const PetIdleFrame frame = petIdleFrameFor(pet_);
  petArtName(pet_, PetPose::Idle, frame, false, name);
  if (!rabbit_.load(name)) return false;
  petArtName(pet_, PetPose::Idle, frame, true, name);
  return rabbitMask_.load(name);
}

void BunnyActivity::onEnter() {
  Activity::onEnter();
  if (!store_.load(pet_)) {
    pet_ = PetCoreState{};
    LOG_INF("BNY", "No save: new pet");
  }
  pet_core_sanitize(pet_, pet_core_production_profile());
  catchUp(true);

  // Loaded once here and dropped in onExit(): render() runs per refresh and must not touch the SD card.
  artOk_ = room_.load("room") && loadRabbit() && feedIcon_.load("feed_icon") && petIcon_.load("pet_icon") &&
           playIcon_.load("play_icon") && loveIcon_.load("love_icon");
  requestUpdate();
}

void BunnyActivity::onExit() {
  catchUp(false);
  room_ = {};
  rabbit_ = {};
  rabbitMask_ = {};
  feedIcon_ = {};
  petIcon_ = {};
  playIcon_ = {};
  loveIcon_ = {};
  Activity::onExit();
}

void BunnyActivity::loop() {
  // An app never names where Back goes; the shelf puts it back in whichever
  // folder opened it. See docs/shelf.md. The global back-swipe gesture arrives
  // as Button::Back too.
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    shelf::leave(renderer, mappedInput);
  }
}

// Growth bar and the three needs, in Bunny's order: growth and love on top,
// fullness and energy beneath. Returns nothing; the caller lays out from y.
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
  loveIcon_.draw(renderer, loveX - 8 - loveIcon_.width(),
                 y + (renderer.getLineHeight(UI_12_FONT_ID) - loveIcon_.height()) / 2);

  const int row2 = barY + kSegmentHeight + 16;
  snprintf(text, sizeof(text), "FULLNESS %u", static_cast<unsigned>(pet_.needs.food));
  renderer.drawText(UI_12_FONT_ID, kMargin, row2, text);
  snprintf(text, sizeof(text), "ENERGY %u", static_cast<unsigned>(pet_.needs.energy));
  renderer.drawText(UI_12_FONT_ID, sw - kMargin - renderer.getTextWidth(UI_12_FONT_ID, text), row2, text);
}

// Feed, pet and play, three equal cells under a rule with dotted dividers.
// Display only for now: the taps arrive with the interaction step.
void BunnyActivity::drawActionBar(const int y) const {
  const int sw = renderer.getScreenWidth();
  const int cell = sw / 3;
  const BunnyArt* icons[] = {&feedIcon_, &petIcon_, &playIcon_};
  const char* labels[] = {"FEED", "PET", "PLAY"};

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

void BunnyActivity::render(RenderLock&&) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const int sw = renderer.getScreenWidth();
  const int sh = renderer.getScreenHeight();

  renderer.clearScreen();
  char title[32];
  stageLabel(pet_, title);
  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, sw, metrics.headerHeight}, title);

  const int bodyY = metrics.topPadding + metrics.headerHeight + metrics.verticalSpacing;
  if (!artOk_) {
    // Placeholder text until the i18n keys exist.
    UITheme::drawCenteredWrappedText(renderer, Rect{0, bodyY, sw, sh - bodyY}, UI_12_FONT_ID,
                                     "Copy the bunny art to /.crosspoint/bunny/ on the SD card.", 4);
    renderer.displayBuffer();
    return;
  }

  drawStats(bodyY);

  const int roomY = bodyY + 96;
  room_.draw(renderer, (sw - room_.width()) / 2, roomY);
  // The mask cuts the rabbit out of the room lines behind it, then the art goes on top.
  const int rx = (sw - rabbit_.width()) / 2;
  const int ry = roomY + 185 - rabbit_.height() / 2;
  rabbitMask_.draw(renderer, rx, ry, false);
  rabbit_.draw(renderer, rx, ry);

  const int barY = roomY + room_.height() + 12;
  drawActionBar(barY);

  char day[16];
  snprintf(day, sizeof(day), "DAY %u", static_cast<unsigned>(pet_.day));
  renderer.drawText(UI_10_FONT_ID, (sw - renderer.getTextWidth(UI_10_FONT_ID, day)) / 2, barY + 150, day);

  renderer.displayBuffer();
}
