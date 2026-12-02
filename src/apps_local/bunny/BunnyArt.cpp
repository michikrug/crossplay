#include "BunnyArt.h"

#include <GfxRenderer.h>
#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>
#include <cstdio>

bool BunnyArt::load(const char* name) {
  bits_.reset();
  char path[64];
  snprintf(path, sizeof(path), "/.crosspoint/bunny/%s.bin", name);

  HalFile file;
  if (!Storage.openFileForRead("BNY", path, file)) {
    LOG_ERR("BNY", "Missing art: %s", path);
    return false;
  }

  uint8_t header[4];
  if (file.read(header, sizeof(header)) != static_cast<int>(sizeof(header))) {
    LOG_ERR("BNY", "Short header: %s", path);
    return false;
  }
  const uint16_t w = header[0] | (header[1] << 8);
  const uint16_t h = header[2] | (header[3] << 8);
  const size_t bytes = static_cast<size_t>((w + 7) / 8) * h;
  // The converter only emits art that fits the panel; a larger header is a corrupt file.
  if (w == 0 || h == 0 || bytes > 64 * 1024) {
    LOG_ERR("BNY", "Bad size %ux%u: %s", w, h, path);
    return false;
  }

  auto buf = makeUniqueNoThrow<uint8_t[]>(bytes);
  if (!buf) {
    LOG_ERR("BNY", "OOM: %u bytes", static_cast<unsigned>(bytes));
    return false;
  }
  if (file.read(buf.get(), bytes) != static_cast<int>(bytes)) {
    LOG_ERR("BNY", "Short body: %s", path);
    return false;
  }
  Ink ink{w, h, -1, -1};
  const int stride = (w + 7) / 8;
  for (int row = 0; row < h; ++row) {
    for (int col = 0; col < w; ++col) {
      if (!(buf[row * stride + (col >> 3)] & (0x80 >> (col & 7)))) continue;
      ink.left = std::min(ink.left, col);
      ink.right = std::max(ink.right, col);
      ink.top = std::min(ink.top, row);
      ink.bottom = std::max(ink.bottom, row);
    }
  }
  // An empty bitmap has no ink; fall back to the whole box.
  ink_ = ink.right < 0 ? Ink{0, 0, w - 1, h - 1} : ink;
  w_ = w;
  h_ = h;
  bits_ = std::move(buf);
  return true;
}

void BunnyArt::draw(const GfxRenderer& renderer, const int x, const int y, const bool black, const bool mirror,
                    const int scale) const {
  if (!bits_) return;
  const int stride = (w_ + 7) / 8;
  for (int row = 0; row < h_; ++row) {
    const uint8_t* line = bits_.get() + static_cast<size_t>(row) * stride;
    for (int col = 0; col < w_; ++col) {
      if (!(line[col >> 3] & (0x80 >> (col & 7)))) continue;
      const int px = x + (mirror ? w_ - 1 - col : col) * scale;
      const int py = y + row * scale;
      for (int dy = 0; dy < scale; ++dy) {
        for (int dx = 0; dx < scale; ++dx) renderer.drawPixel(px + dx, py + dy, black);
      }
    }
  }
}
