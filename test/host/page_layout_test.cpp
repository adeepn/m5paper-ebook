// Build: c++ -std=c++17 -Wall -Wextra -pedantic -Itest/host/stubs -Iinclude src/book/page_layout.cpp src/book/hyphenation.cpp src/book/hyphenation_data.cpp src/book/utf8_utils.cpp test/host/page_layout_test.cpp -o test/host/page_layout_test && test/host/page_layout_test

#include "book/page_layout.h"

#include "book/hyphenation.h"

#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {

int failures = 0;

void Check(bool condition, const std::string& name) {
  if (!condition) {
    std::cerr << "FAIL: " << name << '\n';
    ++failures;
  }
}

void CheckEq(const std::string& actual, const std::string& expected,
             const std::string& name) {
  if (actual != expected) {
    std::cerr << "FAIL: " << name << "\nexpected: " << expected
              << "\nactual:   " << actual << '\n';
    ++failures;
  }
}

void CheckEq(size_t actual, size_t expected, const std::string& name) {
  if (actual != expected) {
    std::cerr << "FAIL: " << name << ": expected " << expected << ", got "
              << actual << '\n';
    ++failures;
  }
}

reader::book::LayoutParams Layout(int width, int height = 10000) {
  reader::book::LayoutParams layout;
  layout.text_w = width;
  layout.text_h = height;
  layout.font_size = 10;
  layout.line_height = 10;
  return layout;
}

std::vector<size_t> Starts(const std::vector<reader::book::LineSpan>& lines) {
  std::vector<size_t> starts;
  for (const auto& line : lines) starts.push_back(line.utf8_start);
  return starts;
}

void CheckStarts(const std::vector<size_t>& actual,
                 const std::vector<size_t>& expected,
                 const std::string& name) {
  if (actual == expected) return;
  std::cerr << "FAIL: " << name << ": expected";
  for (size_t start : expected) std::cerr << ' ' << start;
  std::cerr << ", got";
  for (size_t start : actual) std::cerr << ' ' << start;
  std::cerr << '\n';
  ++failures;
}

void CheckHyphenationPoints(const std::string& word,
                            const std::vector<size_t>& expected) {
  size_t offsets[128];
  const size_t count = reader::book::FindHyphenationPoints(
      reinterpret_cast<const uint8_t*>(word.data()), word.size(), offsets, 128);
  CheckStarts(std::vector<size_t>(offsets, offsets + count), expected,
              "hyphenation points for " + word);
}

void CheckHyphenationRules() {
  CheckHyphenationPoints("hyphenation", {2, 6});
  CheckHyphenationPoints("Hyphenation", {2, 6});
  CheckHyphenationPoints("extraordinary", {2, 5, 7, 9});
  CheckHyphenationPoints("приветствие", {6, 12});
  CheckHyphenationPoints("человек", {4, 8});
  CheckHyphenationPoints("асбест", {4});
  CheckHyphenationPoints("hyphenation,", {2, 6});
  CheckHyphenationPoints("(hyphenation)", {3, 7});
  CheckHyphenationPoints("приветствие.", {6, 12});
  CheckHyphenationPoints("«приветствие»", {8, 14});
  CheckHyphenationPoints("project", {});
  CheckHyphenationPoints("present", {});
  CheckHyphenationPoints("abc123def", {});
  CheckHyphenationPoints("abc123def,", {});
  CheckHyphenationPoints("123hyphenation", {});
  CheckHyphenationPoints("hyphenation123", {});
  CheckHyphenationPoints("NATO", {});
  CheckHyphenationPoints("ПРИВЕТ", {});
  CheckHyphenationPoints("abcd", {});
  CheckHyphenationPoints("mixedслово", {});
}

void CheckJustification() {
  const PageFontCache cache;
  const std::string text = "a b c";
  const auto* data = reinterpret_cast<const uint8_t*>(text.data());
  const auto spacing = reader::book::GetJustificationSpacing(
      data, text.size(), 63, cache, 10);
  CheckEq(static_cast<size_t>(spacing.natural_width), size_t{50},
          "justification natural width");
  CheckEq(static_cast<size_t>(spacing.space_count), size_t{2},
          "justification space count");
  CheckEq(static_cast<size_t>(spacing.extra_per_space), size_t{6},
          "justification distributed pixels");
  CheckEq(static_cast<size_t>(spacing.remainder), size_t{1},
          "justification remainder pixels");
  CheckEq(static_cast<size_t>(spacing.natural_width +
                              spacing.extra_per_space * spacing.space_count +
                              spacing.remainder),
          size_t{63}, "justified line reaches text width");

  const std::string cjk = "中 文";
  const auto* cjk_data = reinterpret_cast<const uint8_t*>(cjk.data());
  const auto cjk_spacing = reader::book::GetJustificationSpacing(
      cjk_data, cjk.size(), 100, cache, 10);
  CheckEq(static_cast<size_t>(cjk_spacing.extra_per_space), size_t{0},
          "CJK-only line is not justified");
  CheckEq(static_cast<size_t>(cjk_spacing.remainder), size_t{0},
          "CJK-only line has no remainder");

  const std::string source = "aa bb cc\nend";
  const auto layout = Layout(50);
  reader::book::LayoutCursor cursor;
  bool filled = false;
  std::string out;
  std::vector<uint8_t> wrapped;
  reader::book::MeasurePage(
      reinterpret_cast<const uint8_t*>(source.data()), source.size(), layout,
      cache, &cursor, &filled, true, &out, &wrapped);
  CheckEq(out, std::string("aa bb\ncc\nend"),
          "wrap marker fixture output");
  CheckStarts(std::vector<size_t>(wrapped.begin(), wrapped.end()), {1, 0},
              "only wrapped lines are justified");
}

void CheckPageBoundaryLookahead() {
  const PageFontCache cache;
  const std::string text = "aa hyphenation tail";
  const auto* data = reinterpret_cast<const uint8_t*>(text.data());
  reader::book::LayoutCursor cursor;
  bool filled = false;
  std::string out;
  std::vector<uint8_t> wrapped;
  const size_t used = reader::book::MeasurePage(
      data, text.size(), Layout(100, 10), cache, &cursor, &filled, false, &out,
      &wrapped);
  CheckEq(used, size_t{9}, "indexed boundary lookahead consumed length");
  CheckEq(out, std::string("aa hyphen-\n"),
          "indexed boundary lookahead restores hyphen");
  Check(filled, "indexed boundary lookahead fills page");
  CheckStarts(std::vector<size_t>(wrapped.begin(), wrapped.end()), {1},
              "indexed boundary final line remains justified");
}

void CheckWrap(const std::string& name, const std::string& text, int width,
               const std::string& expected,
               const std::vector<size_t>& expected_starts) {
  const PageFontCache cache;
  const auto layout = Layout(width);
  reader::book::LayoutCursor cursor;
  bool filled = false;
  std::string out;
  const auto* data = reinterpret_cast<const uint8_t*>(text.data());
  const size_t used = reader::book::MeasurePage(data, text.size(), layout,
                                                 cache, &cursor, &filled, true, &out);
  CheckEq(used, text.size(), name + " used");
  Check(!filled, name + " not filled");
  CheckEq(out, expected, name + " page text");

  std::vector<reader::book::LineSpan> lines;
  reader::book::MeasureLines(data, text.size(), layout, cache, false, &lines);
  CheckStarts(Starts(lines), expected_starts, name + " line starts");
}

void CheckHyphen(const std::string& name, const std::string& hyphen) {
  CheckWrap(name, "foo" + hyphen + "bar", 40, "foo" + hyphen + "\nbar",
            {0, 3 + hyphen.size()});
}

void CheckChunkedText(const std::string& name, const std::string& text,
                      int width, size_t chunk_size,
                      const std::string& expected) {
  const PageFontCache cache;
  const auto layout = Layout(width);
  reader::book::LayoutCursor cursor;
  bool filled = false;
  std::string out;
  size_t offset = 0;
  size_t steps = 0;
  size_t grown_size = 0;
  while (offset < text.size() && steps++ < 100) {
    const size_t remaining = text.size() - offset;
    const size_t requested = grown_size == 0 ? chunk_size : grown_size;
    size_t len = remaining < requested ? remaining : requested;
    while (len < remaining &&
           (static_cast<unsigned char>(text[offset + len]) & 0xC0) == 0x80) {
      ++len;
    }
    const auto* data = reinterpret_cast<const uint8_t*>(text.data() + offset);
    const bool final_input = offset + len == text.size();
    const size_t used = reader::book::MeasurePage(
        data, len, layout, cache, &cursor, &filled, final_input, &out);
    if (used == 0) {
      Check(!final_input, name + " final chunk makes progress");
      if (final_input) break;
      grown_size = len > remaining / 2 ? remaining : len * 2;
      Check(grown_size > len, name + " grows retry window");
      if (grown_size <= len) break;
      continue;
    }
    grown_size = 0;
    offset += used;
  }
  Check(steps < 100, name + " terminates");
  CheckEq(offset, text.size(), name + " consumes input");
  CheckEq(out, expected, name + " output");
}

void CheckChunkedPageBottom() {
  const std::string text = "aa bbbb";
  const auto layout = Layout(60, 10);
  const PageFontCache cache;
  reader::book::LayoutCursor whole_cursor;
  bool whole_filled = false;
  std::string whole_out;
  const auto* data = reinterpret_cast<const uint8_t*>(text.data());
  const size_t whole_used = reader::book::MeasurePage(
      data, text.size(), layout, cache, &whole_cursor, &whole_filled, true, &whole_out);

  reader::book::LayoutCursor cursor;
  bool filled = false;
  std::string out;
  size_t offset = 0;
  size_t steps = 0;
  while (!filled && offset < whole_used && steps++ < 20) {
    const size_t remaining = text.size() - offset;
    const size_t len = remaining < 5 ? remaining : 5;
    const size_t used = reader::book::MeasurePage(
        data + offset, len, layout, cache, &cursor, &filled,
        offset + len == text.size(), &out);
    Check(used > 0 || filled, "chunked page-bottom progress");
    offset += used;
  }
  CheckEq(offset, whole_used, "chunked page-bottom consumed length");
  CheckEq(out, whole_out, "chunked page-bottom output");
  Check(filled == whole_filled, "chunked page-bottom filled flag");
  CheckEq(out, std::string("aa\n"), "chunked page-bottom visible text");
}

void CheckFinalFittingWord() {
  const std::string text = "aa bb";
  const PageFontCache cache;
  reader::book::LayoutCursor cursor;
  bool filled = false;
  std::string out;
  const auto* data = reinterpret_cast<const uint8_t*>(text.data());
  const size_t used = reader::book::MeasurePage(
      data, text.size(), Layout(60, 10), cache, &cursor, &filled, true, &out);
  CheckEq(used, text.size(), "final fitting word consumed length");
  CheckEq(out, text, "final fitting word output");
  Check(!filled, "final fitting word does not fill page");
  std::vector<reader::book::LineSpan> lines;
  reader::book::MeasureLines(data, text.size(), Layout(60, 10), cache, false,
                             &lines);
  CheckStarts(Starts(lines), {0}, "final fitting word line starts");
}

void CheckWindowGrowth() {
  const std::string text = "aa " + std::string(20, 'b');
  const auto layout = Layout(100, 10);
  const PageFontCache cache;
  const auto* data = reinterpret_cast<const uint8_t*>(text.data());
  reader::book::LayoutCursor whole_cursor;
  bool whole_filled = false;
  std::string whole_out;
  const size_t whole_used = reader::book::MeasurePage(
      data, text.size(), layout, cache, &whole_cursor, &whole_filled, true,
      &whole_out);

  reader::book::LayoutCursor cursor;
  bool filled = false;
  std::string out;
  size_t offset = 0;
  size_t chunk_size = 5;
  size_t zero_progress = 0;
  size_t steps = 0;
  while (!filled && offset < text.size() && steps++ < 20) {
    const size_t remaining = text.size() - offset;
    const size_t len = chunk_size < remaining ? chunk_size : remaining;
    const bool final_input = offset + len == text.size();
    const size_t used = reader::book::MeasurePage(
        data + offset, len, layout, cache, &cursor, &filled, final_input, &out);
    Check(used <= len, "window growth consumed length is bounded");
    if (used == 0 && !filled) {
      Check(!final_input, "window growth final chunk makes progress");
      ++zero_progress;
      const size_t next_size = len > remaining / 2 ? remaining : len * 2;
      Check(next_size > len, "window growth increases retry size");
      if (next_size <= len) break;
      chunk_size = next_size;
      continue;
    }
    offset += used;
    chunk_size = 5;
  }
  Check(zero_progress > 0, "window growth exercises zero-progress retry");
  Check(steps < 20, "window growth terminates");
  CheckEq(offset, whole_used, "window growth matches whole consumed length");
  CheckEq(out, whole_out, "window growth matches whole output");
}

void CheckChunkedKinsokuOverflow() {
  const std::string text = "中-。";
  const auto layout = Layout(30, 10);
  const PageFontCache cache;
  const auto* data = reinterpret_cast<const uint8_t*>(text.data());
  reader::book::LayoutCursor cursor;
  bool filled = false;
  std::string out;
  size_t used = reader::book::MeasurePage(data, size_t{4}, layout, cache,
                                           &cursor, &filled, false, &out);
  CheckEq(used, size_t{4}, "kinsoku rollback prefix length");
  CheckEq(out, std::string("中-"), "kinsoku rollback prefix text");
  Check(!filled, "kinsoku rollback prefix not filled");

  used = reader::book::MeasurePage(data + used, text.size() - used, layout,
                                   cache, &cursor, &filled, true, &out);
  CheckEq(used, size_t{3}, "kinsoku overflow consumed length");
  CheckEq(out, text, "kinsoku overflow remains on page");
  Check(!filled, "kinsoku overflow not spuriously filled");
  Check(cursor.x == 33, "kinsoku overflow uses permitted width");
}

std::string NonWhitespace(const std::string& text) {
  std::string result;
  for (char c : text) {
    if (c != ' ' && c != '\t' && c != '\r' && c != '\n') result += c;
  }
  return result;
}

bool ReconstructsSource(const std::string& output,
                        const std::string& source_nonwhitespace) {
  size_t source_index = 0;
  for (size_t i = 0; i < output.size(); ++i) {
    const char c = output[i];
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') continue;
    if (c == '-' && i + 1 < output.size() && output[i + 1] == '\n' &&
        (source_index >= source_nonwhitespace.size() ||
         source_nonwhitespace[source_index] != '-')) {
      continue;
    }
    if (source_index >= source_nonwhitespace.size() ||
        c != source_nonwhitespace[source_index]) {
      return false;
    }
    ++source_index;
  }
  return source_index == source_nonwhitespace.size();
}

size_t VisibleLines(const std::string& text) {
  size_t count = 0;
  bool visible = false;
  for (char c : text) {
    if (c == '\n') {
      if (visible) ++count;
      visible = false;
    } else {
      visible = true;
    }
  }
  if (visible) ++count;
  return count;
}

bool CheckDifferentialCase(const std::string& text,
                           const reader::book::LayoutParams& layout,
                           std::mt19937* rng, size_t case_index) {
  const PageFontCache cache;
  const auto* data = reinterpret_cast<const uint8_t*>(text.data());
  auto fail = [&](const std::string& reason) {
    std::cerr << "FAIL: differential case " << case_index << ": " << reason
              << ", width=" << layout.text_w << ", height=" << layout.text_h
              << ", text=[" << text << "]\n";
    return false;
  };

  reader::book::LayoutCursor whole_cursor;
  bool whole_filled = false;
  std::string whole_out;
  std::vector<uint8_t> whole_wrapped;
  const size_t whole_used = reader::book::MeasurePage(
      data, text.size(), layout, cache, &whole_cursor, &whole_filled, true,
      &whole_out, &whole_wrapped);

  reader::book::LayoutCursor chunk_cursor;
  bool chunk_filled = false;
  std::string chunk_out;
  std::vector<uint8_t> chunk_wrapped;
  std::string trace;
  size_t offset = 0;
  size_t steps = 0;
  bool retry_chunk = false;
  size_t grown_size = 0;
  while (!chunk_filled && (offset < whole_used || whole_filled) &&
         steps++ < 100) {
    const size_t remaining = text.size() - offset;
    size_t len = retry_chunk ? grown_size : 1 + (*rng)() % 16;
    if (len > remaining) len = remaining;
    while (len < remaining &&
           (static_cast<unsigned char>(text[offset + len]) & 0xC0) == 0x80) {
      ++len;
    }
    const bool final_input = offset + len == text.size();
    const size_t used = reader::book::MeasurePage(
        data + offset, len, layout, cache, &chunk_cursor, &chunk_filled,
        final_input, &chunk_out, &chunk_wrapped);
    trace += "offset=" + std::to_string(offset) +
             " len=" + std::to_string(len) + " used=" + std::to_string(used) +
             " final=" + std::to_string(final_input) +
             " filled=" + std::to_string(chunk_filled) +
             " x=" + std::to_string(chunk_cursor.x) +
             " break=" + std::to_string(chunk_cursor.wrap_has_break) +
             " pending=" + std::to_string(chunk_cursor.wrap_pending.size()) +
             " out=[" + chunk_out + "]\n";
    if (used > len) return fail("chunk consumed beyond input");
    if (used == 0 && !chunk_filled) {
      if (final_input) return fail("final chunk made no progress");
      grown_size = len > remaining / 2 ? remaining : len * 2;
      if (grown_size <= len) return fail("retry window did not grow");
      retry_chunk = true;
      continue;
    }
    retry_chunk = false;
    offset += used;
  }
  if (steps >= 100) return fail("chunk comparison did not terminate");
  if (offset != whole_used) {
    std::cerr << "whole_used=" << whole_used << " chunk_used=" << offset
              << " whole_filled=" << whole_filled
              << " chunk_filled=" << chunk_filled << "\nwhole=[" << whole_out
              << "] chunk=[" << chunk_out << "]\n";
    return fail("whole/chunk consumed length mismatch");
  }
  if (chunk_out != whole_out) {
    std::cerr << "whole=[" << whole_out << "] chunk=[" << chunk_out << "]\n"
              << "whole_size=" << whole_out.size()
              << " chunk_size=" << chunk_out.size()
              << " chunk_last="
              << (chunk_out.empty()
                      ? -1
                      : static_cast<unsigned char>(chunk_out.back()))
              << "\n"
              << trace;
    return fail("whole/chunk output mismatch");
  }
  if (chunk_wrapped != whole_wrapped) {
    return fail("whole/chunk wrap metadata mismatch");
  }
  if (chunk_filled != whole_filled) return fail("whole/chunk filled mismatch");

  std::string covered;
  offset = 0;
  size_t pages = 0;
  const int max_lines =
      (layout.text_h - layout.font_size) / layout.line_height + 1;
  while (offset < text.size() && pages++ < 100) {
    reader::book::LayoutCursor cursor;
    bool filled = false;
    std::string out;
    const size_t used = reader::book::MeasurePage(
        data + offset, text.size() - offset, layout, cache, &cursor, &filled,
        true, &out);
    if (used == 0) return fail("pagination made no progress");
    if (VisibleLines(out) > static_cast<size_t>(max_lines)) {
      return fail("page has too many visible lines");
    }
    covered += out;
    offset += used;
  }
  if (pages >= 100) return fail("pagination did not terminate");
  if (offset != text.size()) return fail("pagination consumed length mismatch");
  if (!ReconstructsSource(covered, NonWhitespace(text))) {
    return fail("pagination source reconstruction failed");
  }

  auto tall_layout = layout;
  tall_layout.text_h = 10000;
  reader::book::LayoutCursor cursor;
  bool filled = false;
  std::string out;
  reader::book::MeasurePage(data, text.size(), tall_layout, cache, &cursor,
                            &filled, true, &out);
  std::vector<reader::book::LineSpan> lines;
  reader::book::MeasureLines(data, text.size(), tall_layout, cache, false,
                             &lines);
  std::vector<std::string> visual_lines;
  size_t line_start = 0;
  for (size_t i = 0; i <= out.size(); ++i) {
    if (i == out.size() || out[i] == '\n') {
      visual_lines.push_back(out.substr(line_start, i - line_start));
      line_start = i + 1;
    }
  }
  if (lines.size() != visual_lines.size()) {
    return fail("line count differs from rendered newlines");
  }
  for (size_t i = 0; i < lines.size(); ++i) {
    if (lines[i].utf8_start > text.size()) return fail("invalid line start");
    reader::book::LayoutCursor line_cursor;
    bool line_filled = false;
    std::string line_out;
    reader::book::MeasurePage(data + lines[i].utf8_start,
                              text.size() - lines[i].utf8_start, tall_layout,
                              cache, &line_cursor, &line_filled, true, &line_out);
    const size_t newline = line_out.find('\n');
    const std::string first_line = line_out.substr(0, newline);
    if (first_line != visual_lines[i]) return fail("line start content mismatch");
  }
  return true;
}

void CheckDifferential() {
  constexpr size_t kCases = 3000;
  const std::vector<std::string> tokens = {
      "aa", "bb", "word", "привет", "мир", "中", "文", "字",
      " ", "  ", "   ", "-", "\n", "\r", "abcdefghij",
      "hyphenation", "extraordinary", "приветствие", "великолепный",
      "hyphenation,", "(extraordinary)", "приветствие."};
  for (int hyphenate = 0; hyphenate <= 1; ++hyphenate) {
    std::mt19937 rng(0x5EED1234);
    for (size_t case_index = 0; case_index < kCases; ++case_index) {
      const size_t token_count = 1 + rng() % 14;
      std::string text;
      for (size_t i = 0; i < token_count; ++i) {
        text += tokens[rng() % tokens.size()];
      }
      auto layout = Layout(20 + 10 * (rng() % 8), 10 + 10 * (rng() % 5));
      layout.hyphenate = hyphenate != 0;
      if (!CheckDifferentialCase(text, layout, &rng, case_index)) {
        ++failures;
        return;
      }
    }
    std::cout << "Differential page layout cases passed (hyphenate="
              << hyphenate << "): " << kCases << '\n';
  }
}

void CheckPagination() {
  const std::string text = "alpha beta gamma delta";
  const auto layout = Layout(60, 20);
  const PageFontCache cache;
  const std::vector<std::string> expected_pages = {"alpha\nbeta\n",
                                                    "gamma\ndelta"};
  size_t offset = 0;
  size_t page_index = 0;
  while (offset < text.size()) {
    reader::book::LayoutCursor cursor;
    bool filled = false;
    std::string out;
    const auto* data = reinterpret_cast<const uint8_t*>(text.data() + offset);
    const size_t used = reader::book::MeasurePage(
        data, text.size() - offset, layout, cache, &cursor, &filled, true, &out);
    Check(used > 0, "pagination makes progress");
    if (used == 0) break;
    Check(page_index < expected_pages.size(), "pagination page count");
    if (page_index < expected_pages.size()) {
      CheckEq(out, expected_pages[page_index],
              "pagination page " + std::to_string(page_index));
    }
    Check(filled == (page_index + 1 < expected_pages.size()),
          "pagination filled flag " + std::to_string(page_index));
    offset += used;
    ++page_index;
  }
  CheckEq(offset, text.size(), "pagination consumes source exactly once");
  CheckEq(page_index, expected_pages.size(), "pagination total pages");

  const auto* data = reinterpret_cast<const uint8_t*>(text.data());
  std::vector<reader::book::LineSpan> lines;
  reader::book::MeasureLines(data, text.size(), Layout(60), cache, false,
                             &lines);
  CheckStarts(Starts(lines), {0, 6, 11, 17}, "pagination line starts");
}

void CheckPreservedBehavior() {
  const PageFontCache cache;
  const auto* indent = reinterpret_cast<const uint8_t*>("\xE3\x80\x80\xE3\x80\x80");
  const std::string two_em(reinterpret_cast<const char*>(indent));
  const std::string text = "  ab\r\ncd";
  auto layout = Layout(100);
  layout.paragraph_indent = true;
  reader::book::LayoutCursor cursor;
  cursor.paragraph_start = true;
  bool filled = false;
  std::string out;
  const auto* data = reinterpret_cast<const uint8_t*>(text.data());
  CheckEq(reader::book::MeasurePage(data, text.size(), layout, cache, &cursor,
                                    &filled, true, &out),
          text.size(), "indent used");
  CheckEq(out, two_em + "ab\n" + two_em + "cd", "indent and CR/LF");

  reader::book::LayoutCursor empty_cursor;
  empty_cursor.paragraph_start = true;
  const std::string spaces = " \r ";
  const auto* empty_data = reinterpret_cast<const uint8_t*>(spaces.data());
  CheckEq(reader::book::MeasurePage(empty_data, spaces.size(), layout, cache,
                                    &empty_cursor, &filled, true),
          spaces.size(), "empty-chunk guard");
}

}  // namespace

int main() {
  CheckWrap("Latin words", "alpha beta gamma", 60, "alpha\nbeta\ngamma",
            {0, 6, 11});
  CheckWrap("Russian words", "привет мир", 70, "привет\nмир", {0, 13});
  CheckWrap("word longer than line", "abcdefghij", 40, "abcd\nefgh\nij",
            {0, 4, 8});
  CheckWrap("English syllable hyphenation", "hyphenation", 70,
            "hyphen-\nation", {0, 6});
  CheckWrap("Russian syllable hyphenation", "приветствие", 70,
            "привет-\nствие", {0, 12});
  CheckWrap("hyphenation after a preceding word", "aa hyphenation", 100,
            "aa hyphen-\nation", {0, 9});
  CheckWrap("English punctuation hyphenation", "hyphenation,", 70,
            "hyphen-\nation,", {0, 6});
  CheckWrap("quoted English hyphenation", "(hyphenation)", 80,
            "(hyphen-\nation)", {0, 7});
  CheckWrap("Russian punctuation hyphenation", "приветствие.", 70,
            "привет-\nствие.", {0, 12});
  CheckWrap("quoted Russian hyphenation", "«приветствие»", 80,
            "«привет-\nствие»", {0, 14});
  CheckWrap("CJK to Latin", "中ABC", 40, "中\nABC", {0, 3});
  CheckWrap("Latin to CJK", "AB中CD", 40, "AB中\nCD", {0, 5});
  CheckWrap("CJK characters", "中文字", 40, "中文\n字", {0, 6});
  CheckWrap("CJK overflow punctuation", "中。", 20, "中。", {0});
  CheckWrap("overflowing separator", "a bb c", 40, "a bb\nc", {0, 5});
  CheckWrap("ASCII punctuation stays in word", "aa bbbb,", 70, "aa\nbbbb,",
            {0, 3});
  CheckWrap("spaces at break", "one   two", 60, "one\ntwo", {0, 6});
  CheckWrap("space at width limit", "one two", 30, "one\ntwo", {0, 4});
  CheckWrap("tab at break", "one\ttwo", 40, "one\ntwo", {0, 4});
  CheckHyphen("ASCII hyphen", "-");
  CheckHyphen("Unicode hyphen", "\xE2\x80\x90");
  CheckHyphen("en dash", "\xE2\x80\x93");
  CheckHyphen("em dash", "\xE2\x80\x94");
  CheckWrap("no-break space", "one\xC2\xA0two", 40, "one\xC2\xA0\ntwo",
            {0, 5});
  CheckWrap("single-call consumption", "aa bb", 60, "aa bb", {0});
  for (size_t chunk = 1; chunk <= 8; ++chunk) {
    CheckChunkedText("word spanning chunks " + std::to_string(chunk),
                     "aa bbbb", 60, chunk, "aa\nbbbb");
    CheckChunkedText("hyphen spanning chunks " + std::to_string(chunk),
                     "aa-bbbb", 60, chunk, "aa-\nbbbb");
    CheckChunkedText("spaces spanning chunks " + std::to_string(chunk),
                     "one   two", 30, chunk, "one\ntwo");
    CheckChunkedText("English hyphenation spanning chunks " +
                         std::to_string(chunk),
                     "aa hyphenation", 100, chunk, "aa hyphen-\nation");
    CheckChunkedText("Russian hyphenation spanning chunks " +
                         std::to_string(chunk),
                     "приветствие", 70, chunk, "привет-\nствие");
  }
  const std::string overlong_word(129, 'a');
  std::string overlong_expected;
  for (size_t offset = 0; offset < overlong_word.size(); offset += 4) {
    if (!overlong_expected.empty()) overlong_expected += '\n';
    overlong_expected += overlong_word.substr(offset, 4);
  }
  CheckChunkedText("overlong word spanning chunks", overlong_word, 40, 7,
                   overlong_expected);
  {
    const PageFontCache cache;
    reader::book::LayoutCursor cursor;
    bool filled = false;
    std::string out;
    const auto* data = reinterpret_cast<const uint8_t*>(overlong_word.data());
    CheckEq(reader::book::MeasurePage(data, overlong_word.size(), Layout(40),
                                      cache, &cursor, &filled, false, &out),
            overlong_word.size(),
            "overlong non-final word makes bounded progress");
    CheckEq(out, overlong_expected, "overlong non-final word output");
  }
  CheckWrap("CR in break spaces", "one \r  two", 30, "one\ntwo", {0, 7});
  CheckChunkedText("CJK spanning chunks", "中ABC", 40, 3, "中\nABC");
  CheckChunkedPageBottom();
  CheckPageBoundaryLookahead();
  CheckFinalFittingWord();
  CheckWindowGrowth();
  CheckChunkedKinsokuOverflow();
  CheckHyphenationRules();
  CheckJustification();
  CheckDifferential();
  CheckPagination();
  CheckPreservedBehavior();

  if (failures != 0) {
    std::cerr << failures << " test(s) failed\n";
    return 1;
  }
  std::cout << "All page layout host tests passed\n";
  return 0;
}
