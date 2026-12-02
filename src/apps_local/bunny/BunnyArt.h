#pragma once

#include <cstdint>
#include <memory>

class GfxRenderer;

// One 1-bit bitmap read from /.crosspoint/bunny/<name>.bin, written by
// tools_local/bunny/convert_assets.py. Heap-held only while the object lives, so
// a screen loads what it shows in onEnter() and drops it in onExit().
class BunnyArt {
 public:
  bool load(const char* name);
  bool loaded() const { return bits_ != nullptr; }
  int width() const { return w_; }
  int height() const { return h_; }

  // Where the drawn pixels sit inside the bitmap, inclusive. Art carries blank margins of its own, so
  // lining two things up by their bitmap boxes puts the drawings out of line.
  struct Ink {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
  };
  const Ink& ink() const { return ink_; }

  // Paints only the set bits, so unset pixels stay transparent. `black` false
  // paints them white: that is how a *_mask asset cuts a rabbit out of the room.
  // `mirror` flips it left to right, for a rabbit walking the other way.
  // `scale` 2 doubles every pixel, for the full-page scenes; the renderer clips what leaves the screen.
  void draw(const GfxRenderer& renderer, int x, int y, bool black = true, bool mirror = false, int scale = 1) const;

 private:
  uint16_t w_ = 0;
  uint16_t h_ = 0;
  Ink ink_;
  std::unique_ptr<uint8_t[]> bits_;
};
