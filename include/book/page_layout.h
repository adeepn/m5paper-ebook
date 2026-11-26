#pragma once

// Line-breaking rules shared by page rendering, background indexing and the
// reading settings preview. There is only one implementation, so indexed
// page starts always match what the reader draws.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "fonts/font_buffer.h"

namespace reader {
namespace book {

struct LayoutParams {
  int text_w = 0;       // Text area width in pixels.
  int text_h = 0;       // Text area height in pixels.
  int font_size = 0;    // Glyph height in pixels.
  int line_height = 0;  // font_size * line spacing factor.
  // Replace each paragraph's leading whitespace with a 2-character indent.
  bool paragraph_indent = false;
  // Split non-CJK words at language-specific Liang hyphenation points.
  bool hyphenate = true;
  // Drawing-only setting; kept with layout so readers render what they paginate.
  bool justify = true;
};

// Shared glyph measurement used by wrapping, drawing, and justification.
int GlyphAdvance(const PageFontCache& cache, uint32_t unicode, int font_size);
int MeasureLineWidth(const uint8_t* text, size_t len,
                     const PageFontCache& cache, int font_size);

struct JustificationSpacing {
  int natural_width = 0;
  int space_count = 0;
  int extra_per_space = 0;
  int remainder = 0;
};

// Distributes target_width - natural_width over ASCII spaces. The first
// `remainder` spaces receive one additional pixel. No negative stretching.
JustificationSpacing GetJustificationSpacing(const uint8_t* text, size_t len,
                                             int target_width,
                                             const PageFontCache& cache,
                                             int font_size);

// Pen position inside the text area; carried across chunks of one page.
struct LayoutCursor {
  int x = 0;
  int y = 0;
  // True while nothing visible has been laid out since the start of a
  // paragraph (the start of the text or a '\n'). Set it for a page that
  // starts a paragraph; after a full page it tells whether the next page
  // does.
  bool paragraph_start = false;

  // Wrapping state carried across chunks of one page. `wrap_pending` contains
  // the source bytes since the latest break, allowing output to be reflowed if
  // that word overflows in a later chunk.
  std::string wrap_pending;
  size_t wrap_out_size = 0;
  int wrap_x = 0;
  uint32_t wrap_previous = 0;
  bool wrap_paragraph_start = false;
  bool wrap_has_break = false;
  bool wrap_has_previous = false;
  bool skip_break_spaces = false;
};

// Punctuation that must not start a line (kinsoku).
bool CannotStartLine(uint32_t unicode);

// Characters dropped from the start of a paragraph when indenting.
bool IsIndentSpace(uint32_t unicode);

// Prefix of a standalone EPUB illustration line in `.epc` ("\\x1EIMG:<idx>\\n").
constexpr uint8_t kImagePageSentinel = 0x1E;
constexpr char kImagePagePrefix[] = "\x1EIMG:";

// Parses a standalone illustration page marker produced by `MeasurePage`,
// returning true and storing the 0-based ZIP entry index on match.
bool ParseImagePageMarker(const std::string& text, uint32_t* zip_entry_index);

// Lays out UTF-8 `text` starting at `cursor` using glyph widths from the font
// index (no bitmap I/O). Returns the number of bytes that fit on the page and
// sets `*page_filled` once the page is full.
//
// If `out` is set, the text to draw is appended to it: the laid-out
// characters without '\r', with '\n' at every line break and the indent
// (two U+3000) at paragraph starts. `final_input` is true only when no text
// follows this buffer; non-final chunks may hold back a trailing word. When
// `wrapped_lines` is set, it receives one byte per output newline: 1 for a
// wrap (eligible for justification), 0 for an explicit source newline.
size_t MeasurePage(const uint8_t* text, size_t len, const LayoutParams& layout,
                   const PageFontCache& cache, LayoutCursor* cursor,
                   bool* page_filled, bool final_input,
                   std::string* out = nullptr,
                   std::vector<uint8_t>* wrapped_lines = nullptr);

struct LineSpan {
  // Byte offset in `text` where starting MeasurePage reproduces this line and
  // all following lines.
  size_t utf8_start;
  // True if at least one visible character or paragraph indent sits on this
  // line (the positions where MeasurePage checks text_h).
  bool has_visible;
  // False only in the degenerate case where a 2-em indent wraps before the
  // paragraph's first character, so `utf8_start` still sits right after '\n'.
  bool can_start_page;
  // True when this span is a standalone full-page item (e.g. an EPUB image
  // marker) that cannot share a page with preceding or following lines.
  bool standalone_page;
};

// Wraps UTF-8 `text` into visual lines with the same line-breaking rules as
// MeasurePage (ignoring text_h), used to paginate backward from a mid-book
// anchor in a single linear pass per window.
void MeasureLines(const uint8_t* text, size_t len, const LayoutParams& layout,
                  const PageFontCache& cache, bool start_is_paragraph,
                  std::vector<LineSpan>* lines);

}  // namespace book
}  // namespace reader
