#pragma once

#include <cstdint>

struct CharGlyphInfo {
  int width;
};

class PageFontCache {
 public:
  const CharGlyphInfo* getCharGlyphInfoDirect(uint16_t unicode) const {
    if (unicode == 0x3002) {
      info_.width = 3;
    } else if ((unicode >= 0x3000 && unicode <= 0x303F) ||
               (unicode >= 0x3040 && unicode <= 0x30FF) ||
               (unicode >= 0x3400 && unicode <= 0x4DBF) ||
               (unicode >= 0x4E00 && unicode <= 0x9FFF) ||
               (unicode >= 0xAC00 && unicode <= 0xD7AF) ||
               (unicode >= 0xF900 && unicode <= 0xFAFF) ||
               (unicode >= 0xFF00 && unicode <= 0xFFEF)) {
      info_.width = 20;
    } else {
      info_.width = 10;
    }
    return &info_;
  }

 private:
  mutable CharGlyphInfo info_{10};
};
