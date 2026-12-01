#include "BunnyScene.h"

#include <GfxRenderer.h>

namespace bunnyscene {

namespace {

void fillCircle(const GfxRenderer& r, const int cx, const int cy, const int radius) {
  for (int dy = -radius; dy <= radius; ++dy) {
    for (int dx = -radius; dx <= radius; ++dx) {
      if (dx * dx + dy * dy <= radius * radius) r.drawPixel(cx + dx, cy + dy);
    }
  }
}

// A one-pixel ring: the pixels whose distance from the centre is within half a pixel of the radius.
void ring(const GfxRenderer& r, const int cx, const int cy, const int radius) {
  const int inner = (radius - 1) * (radius - 1);
  const int outer = radius * radius;
  for (int dy = -radius; dy <= radius; ++dy) {
    for (int dx = -radius; dx <= radius; ++dx) {
      const int d = dx * dx + dy * dy;
      if (d <= outer && d > inner) r.drawPixel(cx + dx, cy + dy);
    }
  }
}

}  // namespace

void sparkle(const GfxRenderer& r, const int x, const int y, const int radius) {
  r.drawLine(x - radius, y, x + radius, y);
  r.drawLine(x, y - radius, x, y + radius);
  r.fillRect(x - 1, y - 1, 3, 3);
}

void bag(const GfxRenderer& r, const int x, const int y) {
  r.drawRect(x, y + 13, 58, 66);
  r.drawRect(x + 3, y + 16, 52, 60);
  r.drawLine(x + 4, y + 36, x + 54, y + 36);
  r.drawLine(x + 7, y + 36, x + 17, y + 47);
  r.drawLine(x + 51, y + 36, x + 41, y + 47);
  r.drawRect(x + 24, y + 38, 10, 9);
  r.drawLine(x + 13, y + 13, x + 18, y + 3);
  r.drawLine(x + 18, y + 3, x + 40, y + 3);
  r.drawLine(x + 40, y + 3, x + 45, y + 13);
  for (int stitch = y + 52; stitch < y + 72; stitch += 7) {
    r.drawLine(x + 11, stitch, x + 14, stitch);
    r.drawLine(x + 44, stitch, x + 47, stitch);
  }
}

void footprints(const GfxRenderer& r, const int roomTop, const bool returning) {
  for (int i = 0; i < 5; ++i) {
    const int step = returning ? 4 - i : i;
    const int x = 226 + step * 49;
    const int y = roomTop + 322 - (i % 2) * 12;
    fillCircle(r, x, y, step < 3 ? 4 : 3);
    fillCircle(r, x - 5, y - 7, 2);
    fillCircle(r, x + 4, y - 8, 2);
  }
}

void souvenir(const GfxRenderer& r, const PetPersonalityBranch branch, const int x, const int y) {
  if (branch == PetPersonalityBranch::Foodie) {
    r.drawLine(x + 9, y + 4, x + 9, y + 30);
    r.drawLine(x + 9, y + 8, x + 20, y + 1);
    fillCircle(r, x + 2, y + 27, 7);
    fillCircle(r, x + 15, y + 27, 7);
    fillCircle(r, x + 8, y + 39, 7);
    sparkle(r, x + 9, y + 52, 5);
    return;
  }
  if (branch == PetPersonalityBranch::Affectionate) {
    r.drawLine(x + 10, y + 18, x + 10, y + 49);
    r.drawLine(x + 10, y + 35, x + 21, y + 28);
    ring(r, x + 10, y + 12, 5);
    ring(r, x + 10, y + 1, 6);
    ring(r, x + 20, y + 8, 6);
    ring(r, x + 17, y + 19, 6);
    ring(r, x + 3, y + 19, 6);
    ring(r, x, y + 8, 6);
    sparkle(r, x + 10, y + 57, 5);
    return;
  }
  // Active, and the default for a child that has not chosen yet.
  r.drawLine(x, y + 34, x + 8, y);
  r.drawLine(x + 8, y, x + 17, y + 34);
  r.drawLine(x + 3, y + 16, x + 13, y + 16);
  r.drawLine(x + 8, y + 3, x + 8, y + 30);
  r.drawLine(x + 8, y + 11, x - 2, y + 5);
  r.drawLine(x + 8, y + 20, x + 20, y + 12);
  sparkle(r, x + 9, y + 45, 5);
}

void birds(const GfxRenderer& r, const int roomTop) {
  // Bunny alternates two frames; one refresh per frame is not worth it here, so both flocks are drawn.
  r.drawLine(90, roomTop + 64, 101, roomTop + 56);
  r.drawLine(101, roomTop + 56, 112, roomTop + 64);
  r.drawLine(116, roomTop + 76, 128, roomTop + 68);
  r.drawLine(128, roomTop + 68, 140, roomTop + 76);
  r.drawLine(102, roomTop + 76, 113, roomTop + 68);
  r.drawLine(113, roomTop + 68, 124, roomTop + 76);
}

void motionLines(const GfxRenderer& r, const int roomTop) {
  r.drawLine(282, roomTop + 158, 264, roomTop + 151);
  r.drawLine(286, roomTop + 144, 273, roomTop + 131);
  r.drawLine(292, roomTop + 131, 286, roomTop + 114);
}

}  // namespace bunnyscene
