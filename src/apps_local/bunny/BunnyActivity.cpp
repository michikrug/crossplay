#include "BunnyActivity.h"

#include <Memory.h>

#include "../../components/UITheme.h"
#include "../Shelf.h"
#include "fontIds.h"

std::unique_ptr<Activity> BunnyActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return makeUniqueNoThrow<BunnyActivity>(renderer, mappedInput);
}

void BunnyActivity::onEnter() {
  Activity::onEnter();
  // Loaded once here and dropped in onExit(): render() runs per refresh and must not touch the SD card.
  artOk_ = room_.load("room") && idle_.load("idle") && idleMask_.load("idle_mask");
  requestUpdate();
}

void BunnyActivity::onExit() {
  room_ = {};
  idle_ = {};
  idleMask_ = {};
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

void BunnyActivity::render(RenderLock&&) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const int sw = renderer.getScreenWidth();
  const int sh = renderer.getScreenHeight();

  renderer.clearScreen();
  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, sw, metrics.headerHeight}, "Bunny");

  const int bodyY = metrics.topPadding + metrics.headerHeight + metrics.verticalSpacing;
  const int bodyH = sh - bodyY - metrics.buttonHintsHeight - metrics.verticalSpacing;
  if (!artOk_) {
    // Placeholder text until the i18n keys exist.
    UITheme::drawCenteredWrappedText(renderer, Rect{0, bodyY, sw, bodyH}, UI_12_FONT_ID,
                                     "Copy the bunny art to /.crosspoint/bunny/ on the SD card.", 4);
  } else {
    const int roomX = (sw - room_.width()) / 2;
    room_.draw(renderer, roomX, bodyY);
    // The mask cuts the rabbit out of the room lines behind it, then the art goes on top.
    const int rx = (sw - idle_.width()) / 2;
    const int ry = bodyY + room_.height() - idle_.height();
    idleMask_.draw(renderer, rx, ry, false);
    idle_.draw(renderer, rx, ry);
  }

  const auto labels = mappedInput.mapLabels("Back", "", "", "");
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);

  renderer.displayBuffer();
}
