#pragma once

// Line art for the outing scenes, ported from Sticky Bunny's desktop_pet_pages (MIT,
// https://github.com/limengdu/reTerminal_Sticky_Bunny). Everything here is drawn,
// not loaded: the bag, the paw trail, the sparkles and one souvenir per personality.

#include "PetCore.h"

class GfxRenderer;

namespace bunnyscene {

void sparkle(const GfxRenderer& r, int x, int y, int radius);
// A travelling bag, 58px wide, with its top-left at (x, y).
void bag(const GfxRenderer& r, int x, int y);
// A paw trail along the bottom of the room, fading toward the edge it left by.
void footprints(const GfxRenderer& r, int roomTop, bool returning);
// What the rabbit brings home: a carrot, a flower or a tree, by personality.
void souvenir(const GfxRenderer& r, PetPersonalityBranch branch, int x, int y);
// Birds crossing the empty room while the rabbit is out.
void birds(const GfxRenderer& r, int roomTop);
// Short lines behind the rabbit as it hurries off.
void motionLines(const GfxRenderer& r, int roomTop);

}  // namespace bunnyscene
