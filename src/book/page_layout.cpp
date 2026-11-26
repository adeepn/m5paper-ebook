#include "book/page_layout.h"

#include <cstring>

#include "book/utf8_utils.h"

namespace reader {
namespace book {
namespace {

constexpr uint32_t kIdeographicSpace = 0x3000;
// Two U+3000 in UTF-8.
constexpr char kIndentText[] = "\xE3\x80\x80\xE3\x80\x80";

void Append(std::string* out, const uint8_t* p, int bytes) {
  if (out) out->append(reinterpret_cast<const char*>(p), bytes);
}

// Returns the byte length of a standalone `\x1E...\n` line starting at `p`
// (including its trailing `\n`, or up to `end` at EOF).
size_t ImageMarkerLineBytes(const uint8_t* p, const uint8_t* end) {
  const uint8_t* q = p + 1;
  while (q < end && *q != '\n') ++q;
  if (q < end && *q == '\n') ++q;
  return static_cast<size_t>(q - p);
}

bool IsCjkLike(uint32_t u) {
  return (u >= 0x1100 && u <= 0x11FF) ||  // Hangul Jamo
         (u >= 0x3000 && u <= 0x303F) ||  // CJK symbols and punctuation
         (u >= 0x3040 && u <= 0x30FF) ||  // Hiragana and Katakana
         (u >= 0x3130 && u <= 0x318F) ||  // Hangul Compatibility Jamo
         (u >= 0x31F0 && u <= 0x31FF) ||  // Katakana Phonetic Extensions
         (u >= 0x3400 && u <= 0x4DBF) ||  // CJK Extension A
         (u >= 0x4E00 && u <= 0x9FFF) ||  // CJK Unified Ideographs
         (u >= 0xA960 && u <= 0xA97F) ||  // Hangul Jamo Extended-A
         (u >= 0xAC00 && u <= 0xD7AF) ||  // Hangul Syllables
         (u >= 0xD7B0 && u <= 0xD7FF) ||  // Hangul Jamo Extended-B
         (u >= 0xF900 && u <= 0xFAFF) ||  // CJK Compatibility Ideographs
         (u >= 0xFF00 && u <= 0xFFEF);    // Fullwidth and halfwidth forms
}

enum class CharClass { kWord, kCjk, kSpace, kHyphen };

CharClass ClassifyChar(uint32_t u) {
  if (IsCjkLike(u)) return CharClass::kCjk;
  if (u == ' ' || u == '\t') return CharClass::kSpace;
  if (u == '-' || u == 0x2010 || u == 0x2013 || u == 0x2014) {
    return CharClass::kHyphen;
  }
  return CharClass::kWord;
}

struct WrapCheckpoint {
  const uint8_t* p;
  int x;
  size_t out_size;
  const uint8_t* page_end;
  bool paragraph_start;
};

class LineWrapState {
 public:
  void ResetLine() {
    has_break_ = false;
    has_previous_ = false;
    previous_unicode_ = 0;
  }

  void BeforeChar(uint32_t u, const WrapCheckpoint& before) {
    const CharClass current = ClassifyChar(u);
    if (has_previous_ &&
        ((previous_ == CharClass::kCjk && current == CharClass::kWord) ||
         (previous_ == CharClass::kWord && current == CharClass::kCjk))) {
      last_break_ = before;
      has_break_ = true;
    }
  }

  void Commit(uint32_t u, const WrapCheckpoint& before,
              const WrapCheckpoint& after) {
    const CharClass current = ClassifyChar(u);
    if (current == CharClass::kSpace) {
      if (!has_previous_ || previous_ != CharClass::kSpace) {
        last_break_ = before;
        has_break_ = true;
      }
    } else if (current == CharClass::kHyphen) {
      last_break_ = after;
      has_break_ = true;
    }
    previous_ = current;
    previous_unicode_ = u;
    has_previous_ = true;
  }

  bool Rewind(uint32_t u, WrapCheckpoint* checkpoint) const {
    if (IsCjkLike(u) || ClassifyChar(u) == CharClass::kSpace ||
        !has_break_) {
      return false;
    }
    *checkpoint = last_break_;
    return true;
  }

  bool BreakCheckpoint(WrapCheckpoint* checkpoint) const {
    if (!has_break_) return false;
    *checkpoint = last_break_;
    return true;
  }

  void RestoreBreak(const WrapCheckpoint& checkpoint) {
    last_break_ = checkpoint;
    has_break_ = true;
  }

  void RestorePrevious(uint32_t u) {
    previous_ = ClassifyChar(u);
    previous_unicode_ = u;
    has_previous_ = true;
  }

  bool HasPrevious() const { return has_previous_; }
  uint32_t PreviousUnicode() const { return previous_unicode_; }

 private:
  WrapCheckpoint last_break_{nullptr, 0, 0, nullptr, false};
  CharClass previous_ = CharClass::kWord;
  uint32_t previous_unicode_ = 0;
  bool has_break_ = false;
  bool has_previous_ = false;
};

const uint8_t* SkipBreakSpaces(const uint8_t* p, const uint8_t* end) {
  while (p < end) {
    int bytes = 0;
    const uint32_t u = Utf8Utils::getNextCharUnicode(p, end, bytes);
    if (bytes == 0) break;
    if (u != '\r' && u != ' ' && u != '\t') break;
    p += bytes;
  }
  return p;
}

}  // namespace

bool ParseImagePageMarker(const std::string& text, uint32_t* zip_entry_index) {
  constexpr size_t kPrefixLen = sizeof(kImagePagePrefix) - 1;
  if (text.size() <= kPrefixLen ||
      std::memcmp(text.data(), kImagePagePrefix, kPrefixLen) != 0) {
    return false;
  }
  uint64_t val = 0;
  size_t digits = 0;
  for (size_t i = kPrefixLen; i < text.size(); ++i) {
    const char c = text[i];
    if (c == '\n' || c == '\r') break;
    if (c < '0' || c > '9') return false;
    val = val * 10 + static_cast<uint64_t>(c - '0');
    if (val > 0xFFFFFFFFull) return false;
    ++digits;
  }
  if (digits == 0) return false;
  if (zip_entry_index) *zip_entry_index = static_cast<uint32_t>(val);
  return true;
}

bool CannotStartLine(uint32_t unicode) {
  switch (unicode) {
    case 0x3002:  // 。
    case 0x3001:  // 、
    case 0xFF0C:  // ，
    case 0xFF1B:  // ；
    case 0xFF1A:  // ：
    case 0xFF1F:  // ？
    case 0xFF01:  // ！
    case 0xFF09:  // ）
    case 0x3011:  // 】
    case 0x300F:  // 』
    case 0x300D:  // 」
    case '!':
    case '?':
    case ',':
    case '.':
    case ';':
    case ':':
    case ')':
    case ']':
    case '}':
      return true;
    default:
      return false;
  }
}

bool IsIndentSpace(uint32_t unicode) {
  return unicode == ' ' || unicode == '\t' || unicode == kIdeographicSpace ||
         unicode == 0x00A0;
}

size_t MeasurePage(const uint8_t* text, size_t len, const LayoutParams& layout,
                   const PageFontCache& cache, LayoutCursor* cursor,
                   bool* page_filled, bool final_input, std::string* out) {
  const uint8_t* p = text;
  const uint8_t* end = text + len;
  const uint8_t* page_end = p;
  const float overflow_w = layout.text_w * 1.15f;
  *page_filled = false;
  const bool entry_has_previous = cursor->wrap_has_previous;
  const uint32_t entry_previous = cursor->wrap_previous;
  LineWrapState wrap;
  if (cursor->wrap_has_break) {
    wrap.RestoreBreak(WrapCheckpoint{nullptr, cursor->wrap_x,
                                     cursor->wrap_out_size, nullptr,
                                     cursor->wrap_paragraph_start});
  }
  if (cursor->wrap_has_previous) {
    wrap.RestorePrevious(cursor->wrap_previous);
  }
  bool skip_break_spaces = cursor->skip_break_spaces;

  auto advance = [&](uint32_t u) {
    const CharGlyphInfo* info = cache.getCharGlyphInfoDirect(u);
    return info ? static_cast<int>(info->width)
                : (u == ' ' ? layout.font_size / 2 : layout.font_size);
  };
  auto commit_char = [&](uint32_t u, int bytes, int char_w) {
    const WrapCheckpoint before{p, cursor->x, out ? out->size() : 0, page_end,
                                cursor->paragraph_start};
    Append(out, p, bytes);
    cursor->x += char_w;
    cursor->paragraph_start = false;
    p += bytes;
    page_end = p;
    const WrapCheckpoint after{p, cursor->x, out ? out->size() : 0, page_end,
                               false};
    wrap.Commit(u, before, after);
  };
  auto replay_pending = [&](const uint8_t* q, const uint8_t* q_end,
                            bool* skip_leading, bool local_breaks) {
    while (q < q_end) {
      int q_bytes = 0;
      const uint32_t q_u = Utf8Utils::getNextCharUnicode(q, q_end, q_bytes);
      if (q_bytes == 0) {
        ++q;
        continue;
      }
      if (q_u == '\r') {
        q += q_bytes;
        continue;
      }
      if (*skip_leading && (q_u == ' ' || q_u == '\t')) {
        q += q_bytes;
        continue;
      }
      if (cursor->y + layout.font_size > layout.text_h) return false;
      *skip_leading = false;
      const WrapCheckpoint before{
          local_breaks ? q : nullptr, cursor->x, out ? out->size() : 0,
          local_breaks ? q : nullptr, cursor->paragraph_start};
      wrap.BeforeChar(q_u, before);
      const int q_w = advance(q_u);
      if (cursor->x > 0 && cursor->x + q_w > layout.text_w &&
          !(IsCjkLike(q_u) && CannotStartLine(q_u) &&
            cursor->x + q_w <= overflow_w)) {
        if (out) out->push_back('\n');
        cursor->x = 0;
        cursor->y += layout.line_height;
        wrap.ResetLine();
        if (cursor->y + layout.font_size > layout.text_h) return false;
      }
      Append(out, q, q_bytes);
      cursor->x += q_w;
      cursor->paragraph_start = false;
      q += q_bytes;
      const WrapCheckpoint after{
          local_breaks ? q : nullptr, cursor->x, out ? out->size() : 0,
          local_breaks ? q : nullptr, false};
      wrap.Commit(q_u, before, after);
    }
    return true;
  };

  while (p < end) {
    if (cursor->y > layout.text_h) {
      *page_filled = true;
      break;
    }
    if (*p == kImagePageSentinel && cursor->x == 0) {
      if (cursor->y > 0) {
        *page_filled = true;
        break;
      }
      const size_t marker_bytes = ImageMarkerLineBytes(p, end);
      Append(out, p, static_cast<int>(marker_bytes));
      p += marker_bytes;
      page_end = p;
      cursor->x = 0;
      cursor->y = layout.text_h + 1;
      cursor->paragraph_start = true;
      wrap.ResetLine();
      skip_break_spaces = false;
      continue;
    }
    int bytes = 0;
    uint32_t u = Utf8Utils::getNextCharUnicode(p, end, bytes);
    if (bytes == 0) {
      p++;
      page_end = p;
      cursor->paragraph_start = false;
      continue;
    }
    if (u == '\n') {
      if (out) out->push_back('\n');
      cursor->x = 0;
      cursor->y += layout.line_height;
      cursor->paragraph_start = true;
      p += bytes;
      page_end = p;
      wrap.ResetLine();
      skip_break_spaces = false;
      continue;
    }
    if (u == '\r') {
      p += bytes;
      page_end = p;
      continue;
    }
    WrapCheckpoint full_checkpoint;
    if (p == text && u != ' ' && u != '\t' && cursor->x >= layout.text_w &&
        cursor->y + layout.line_height + layout.font_size > layout.text_h &&
        wrap.BreakCheckpoint(&full_checkpoint) &&
        full_checkpoint.p == nullptr &&
        !(IsCjkLike(u) && CannotStartLine(u) && cursor->x + advance(u) <= overflow_w)) {
      if (out) out->push_back('\n');
      *page_filled = true;
      break;
    }
    if (skip_break_spaces) {
      if (u == ' ' || u == '\t') {
        p += bytes;
        page_end = p;
        continue;
      }
      skip_break_spaces = false;
    }
    if (layout.paragraph_indent && cursor->paragraph_start) {
      // The paragraph's own leading whitespace is replaced by the indent.
      // page_end stays before it, so a page that breaks here starts right
      // after the '\n' and is indented too.
      if (IsIndentSpace(u)) {
        p += bytes;
        continue;
      }
      if (cursor->y + layout.font_size > layout.text_h) {
        *page_filled = true;
        break;
      }
      if (out) out->append(kIndentText);
      cursor->x += 2 * advance(kIdeographicSpace);
      cursor->paragraph_start = false;
    }

    wrap.BeforeChar(
        u, WrapCheckpoint{p, cursor->x, out ? out->size() : 0, page_end,
                          cursor->paragraph_start});
    const int char_w = advance(u);

    if (cursor->x + char_w > layout.text_w) {
      if (cursor->x == 0) {
        commit_char(u, bytes, char_w);
        continue;
      } else if (IsCjkLike(u) && CannotStartLine(u) && cursor->x + char_w <= overflow_w) {
        commit_char(u, bytes, char_w);
        continue;
      } else {
        WrapCheckpoint checkpoint;
        const bool rewind = wrap.Rewind(u, &checkpoint);
        if (rewind && checkpoint.p == nullptr) {
          if (out) {
            out->resize(checkpoint.out_size);
            while (!out->empty() &&
                   (out->back() == ' ' || out->back() == '\t')) {
              out->pop_back();
            }
            out->push_back('\n');
          }
          cursor->x = 0;
          cursor->y += layout.line_height;
          cursor->paragraph_start = false;
          wrap.ResetLine();
          skip_break_spaces = false;
          bool skip_leading = true;
          const auto* pending = reinterpret_cast<const uint8_t*>(
              cursor->wrap_pending.data());
          const bool replayed =
              replay_pending(pending, pending + cursor->wrap_pending.size(),
                             &skip_leading, false) &&
              replay_pending(text, p, &skip_leading, true) &&
              replay_pending(p, p + bytes, &skip_leading, true);
          if (!replayed) {
            if (out) {
              out->resize(checkpoint.out_size);
              while (!out->empty() &&
                     (out->back() == ' ' || out->back() == '\t')) {
                out->pop_back();
              }
              out->push_back('\n');
            }
            cursor->x = 0;
            cursor->wrap_pending.clear();
            cursor->wrap_has_break = false;
            *page_filled = true;
            const uint8_t* consumed = SkipBreakSpaces(text, p);
            return consumed - text;
          }
          p += bytes;
          page_end = p;
          wrap.RestorePrevious(u);
          continue;
        }
        if (rewind) {
          p = checkpoint.p;
          cursor->x = checkpoint.x;
          cursor->paragraph_start = checkpoint.paragraph_start;
          if (out) out->resize(checkpoint.out_size);
          page_end = checkpoint.page_end;
        }
        if (out) out->push_back('\n');
        cursor->x = 0;
        cursor->y += layout.line_height;
        wrap.ResetLine();
        skip_break_spaces = true;
        const uint8_t* break_start = p;
        p = SkipBreakSpaces(p, end);
        if (p != break_start) page_end = p;
        continue;
      }
    }

    if (cursor->y + layout.font_size > layout.text_h) {
      *page_filled = true;
      break;
    }

    commit_char(u, bytes, char_w);
  }

  // Whitespace-only paragraph chunks must not be offered again forever.
  if (!*page_filled && (page_end == text || cursor->paragraph_start)) {
    page_end = end;
  }
  cursor->wrap_has_previous = wrap.HasPrevious();
  cursor->wrap_previous = wrap.PreviousUnicode();
  cursor->skip_break_spaces = skip_break_spaces;
  WrapCheckpoint checkpoint;
  const bool next_line_is_full =
      cursor->y + layout.line_height + layout.font_size > layout.text_h;
  const bool kinsoku_overflow =
      wrap.HasPrevious() && IsCjkLike(wrap.PreviousUnicode()) &&
      CannotStartLine(wrap.PreviousUnicode()) && cursor->x > layout.text_w &&
      cursor->x <= overflow_w;
  if (!final_input && !*page_filled && next_line_is_full && !kinsoku_overflow &&
      wrap.BreakCheckpoint(&checkpoint)) {
    if (checkpoint.p != nullptr && checkpoint.p > text) {
      if (out) out->resize(checkpoint.out_size);
      cursor->x = checkpoint.x;
      cursor->paragraph_start = checkpoint.paragraph_start;
      cursor->wrap_out_size = checkpoint.out_size;
      cursor->wrap_x = checkpoint.x;
      cursor->wrap_paragraph_start = checkpoint.paragraph_start;
      cursor->wrap_pending.clear();
      cursor->wrap_has_break = true;
      cursor->skip_break_spaces = false;
      return checkpoint.page_end - text;
    }
    if (checkpoint.p == text && (*text == ' ' || *text == '\t')) {
      const uint8_t* consumed = SkipBreakSpaces(text, end);
      if (out) out->resize(checkpoint.out_size);
      cursor->x = checkpoint.x;
      cursor->paragraph_start = checkpoint.paragraph_start;
      const uint8_t* q = text;
      while (q < consumed) {
        int q_bytes = 0;
        const uint32_t q_u = Utf8Utils::getNextCharUnicode(q, consumed, q_bytes);
        if (q_u == ' ' || q_u == '\t') {
          Append(out, q, q_bytes);
          cursor->x += advance(q_u);
          cursor->paragraph_start = false;
        }
        q += q_bytes;
      }
      cursor->wrap_out_size = checkpoint.out_size;
      cursor->wrap_x = checkpoint.x;
      cursor->wrap_paragraph_start = checkpoint.paragraph_start;
      cursor->wrap_pending.assign(reinterpret_cast<const char*>(text),
                                  static_cast<size_t>(consumed - text));
      cursor->wrap_has_break = true;
      cursor->skip_break_spaces = false;
      return consumed - text;
    }
    {
      if (out) out->resize(checkpoint.out_size);
      cursor->x = checkpoint.x;
      cursor->paragraph_start = checkpoint.paragraph_start;
      cursor->wrap_out_size = checkpoint.out_size;
      cursor->wrap_x = checkpoint.x;
      cursor->wrap_paragraph_start = checkpoint.paragraph_start;
      if (checkpoint.p != nullptr) {
        cursor->wrap_pending.clear();
      } else {
        const auto* pending = reinterpret_cast<const uint8_t*>(
            cursor->wrap_pending.data());
        const uint8_t* q = pending;
        const uint8_t* q_end = pending + cursor->wrap_pending.size();
        while (q < q_end) {
          int q_bytes = 0;
          const uint32_t q_u = Utf8Utils::getNextCharUnicode(q, q_end, q_bytes);
          if (q_u != '\r') {
            Append(out, q, q_bytes);
            cursor->x += advance(q_u);
            cursor->paragraph_start = false;
          }
          q += q_bytes;
        }
      }
      cursor->wrap_has_break = true;
      cursor->skip_break_spaces = false;
      cursor->wrap_has_previous = entry_has_previous;
      cursor->wrap_previous = entry_previous;
      return 0;
    }
  }
  if (!*page_filled && wrap.BreakCheckpoint(&checkpoint)) {
    cursor->wrap_out_size = checkpoint.out_size;
    cursor->wrap_x = checkpoint.x;
    cursor->wrap_paragraph_start = checkpoint.paragraph_start;
    if (checkpoint.p == nullptr) {
      cursor->wrap_pending.append(reinterpret_cast<const char*>(text), len);
    } else {
      cursor->wrap_pending.assign(reinterpret_cast<const char*>(checkpoint.p),
                                  static_cast<size_t>(end - checkpoint.p));
    }
    cursor->wrap_has_break = true;
  } else {
    cursor->wrap_pending.clear();
    cursor->wrap_has_break = false;
  }
  return page_end - text;
}

void MeasureLines(const uint8_t* text, size_t len, const LayoutParams& layout,
                  const PageFontCache& cache, bool start_is_paragraph,
                  std::vector<LineSpan>* lines) {
  lines->clear();
  lines->push_back(LineSpan{0, false, true, false});
  const uint8_t* p = text;
  const uint8_t* end = text + len;
  const float overflow_w = layout.text_w * 1.15f;
  int x = 0;
  bool paragraph_start = start_is_paragraph;
  size_t para_start_offset = start_is_paragraph ? 0 : len + 1;
  LineWrapState wrap;

  auto advance = [&](uint32_t u) {
    const CharGlyphInfo* info = cache.getCharGlyphInfoDirect(u);
    return info ? static_cast<int>(info->width)
                : (u == ' ' ? layout.font_size / 2 : layout.font_size);
  };
  auto commit_char = [&](uint32_t u, int bytes, int char_w) {
    const WrapCheckpoint before{p, x, 0, nullptr, paragraph_start};
    lines->back().has_visible = true;
    x += char_w;
    paragraph_start = false;
    p += bytes;
    const WrapCheckpoint after{p, x, 0, nullptr, false};
    wrap.Commit(u, before, after);
  };

  while (p < end) {
    const size_t pos = static_cast<size_t>(p - text);
    if (*p == kImagePageSentinel && x == 0) {
      const size_t marker_bytes = ImageMarkerLineBytes(p, end);
      if (!lines->back().has_visible && lines->back().utf8_start == pos) {
        lines->back().has_visible = true;
        lines->back().can_start_page = true;
        lines->back().standalone_page = true;
      } else {
        lines->push_back(LineSpan{pos, true, true, true});
      }
      p += marker_bytes;
      x = 0;
      paragraph_start = true;
      para_start_offset = static_cast<size_t>(p - text);
      lines->push_back(LineSpan{para_start_offset, false, true, false});
      wrap.ResetLine();
      continue;
    }
    int bytes = 0;
    const uint32_t u = Utf8Utils::getNextCharUnicode(p, end, bytes);
    if (bytes == 0) {
      p++;
      paragraph_start = false;
      continue;
    }
    if (u == '\n') {
      x = 0;
      paragraph_start = true;
      p += bytes;
      para_start_offset = static_cast<size_t>(p - text);
      lines->push_back(LineSpan{para_start_offset, false, true, false});
      wrap.ResetLine();
      continue;
    }
    if (u == '\r') {
      p += bytes;
      continue;
    }
    if (layout.paragraph_indent && paragraph_start) {
      if (IsIndentSpace(u)) {
        p += bytes;
        continue;
      }
      lines->back().has_visible = true;
      x += 2 * advance(kIdeographicSpace);
      paragraph_start = false;
    }

    wrap.BeforeChar(u, WrapCheckpoint{p, x, 0, nullptr, paragraph_start});
    const int char_w = advance(u);
    if (x + char_w > layout.text_w) {
      if (x == 0) {
        commit_char(u, bytes, char_w);
        continue;
      } else if (IsCjkLike(u) && CannotStartLine(u) && x + char_w <= overflow_w) {
        commit_char(u, bytes, char_w);
        continue;
      } else {
        WrapCheckpoint checkpoint;
        if (wrap.Rewind(u, &checkpoint)) {
          p = checkpoint.p;
          x = checkpoint.x;
          paragraph_start = checkpoint.paragraph_start;
        }
        x = 0;
        p = SkipBreakSpaces(p, end);
        const size_t start = static_cast<size_t>(p - text);
        lines->push_back(
            LineSpan{start, false, start != para_start_offset, false});
        wrap.ResetLine();
        continue;
      }
    }

    commit_char(u, bytes, char_w);
  }
}

}  // namespace book
}  // namespace reader
