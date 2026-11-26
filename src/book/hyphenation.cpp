#include "book/hyphenation.h"

#include <algorithm>
#include <cstring>

#include "book/hyphenation_data.h"
#include "book/utf8_utils.h"

namespace reader {
namespace book {
namespace {

constexpr size_t kMaxWordChars = kMaxHyphenationWordChars;
constexpr size_t kMaxPaddedChars = kMaxWordChars + 2;
constexpr size_t kMaxEncodedBytes = kMaxPaddedChars * 4;

enum class Script { kNone, kCyrillic, kLatin, kMixed };

Script CharScript(uint32_t u) {
  if ((u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z')) {
    return Script::kLatin;
  }
  if (u >= 0x0400 && u <= 0x04FF) return Script::kCyrillic;
  return Script::kNone;
}

bool IsUpper(uint32_t u) {
  return (u >= 'A' && u <= 'Z') || (u >= 0x0410 && u <= 0x042F) ||
         u == 0x0401;
}

uint32_t Lower(uint32_t u) {
  if (u >= 'A' && u <= 'Z') return u + ('a' - 'A');
  if (u >= 0x0410 && u <= 0x042F) return u + 0x20;
  if (u == 0x0401) return 0x0451;
  return u;
}

size_t AppendUtf8(uint32_t u, uint8_t* out) {
  if (u < 0x80) {
    out[0] = static_cast<uint8_t>(u);
    return 1;
  }
  if (u < 0x800) {
    out[0] = static_cast<uint8_t>(0xC0 | (u >> 6));
    out[1] = static_cast<uint8_t>(0x80 | (u & 0x3F));
    return 2;
  }
  if (u < 0x10000) {
    out[0] = static_cast<uint8_t>(0xE0 | (u >> 12));
    out[1] = static_cast<uint8_t>(0x80 | ((u >> 6) & 0x3F));
    out[2] = static_cast<uint8_t>(0x80 | (u & 0x3F));
    return 3;
  }
  out[0] = static_cast<uint8_t>(0xF0 | (u >> 18));
  out[1] = static_cast<uint8_t>(0x80 | ((u >> 12) & 0x3F));
  out[2] = static_cast<uint8_t>(0x80 | ((u >> 6) & 0x3F));
  out[3] = static_cast<uint8_t>(0x80 | (u & 0x3F));
  return 4;
}

int CompareKey(const uint8_t* record, const uint8_t* key, size_t key_len) {
  const size_t record_len = record[0];
  const size_t common = std::min(record_len, key_len);
  const int compared = std::memcmp(record + 2, key, common);
  if (compared != 0) return compared;
  if (record_len < key_len) return -1;
  if (record_len > key_len) return 1;
  return 0;
}

const uint8_t* FindRecord(const uint8_t* data, const uint32_t* offsets,
                          size_t count, const uint8_t* key, size_t key_len) {
  size_t lo = 0;
  size_t hi = count;
  while (lo < hi) {
    const size_t middle = lo + (hi - lo) / 2;
    if (CompareKey(data + offsets[middle], key, key_len) < 0) {
      lo = middle + 1;
    } else {
      hi = middle;
    }
  }
  if (lo >= count) return nullptr;
  const uint8_t* record = data + offsets[lo];
  return CompareKey(record, key, key_len) == 0 ? record : nullptr;
}

size_t ExceptionPoints(const HyphenationPatternSet& set,
                       const uint8_t* lowercase, size_t lowercase_len,
                       size_t word_count, const size_t* source_offsets,
                       size_t* break_offsets, size_t capacity, bool* matched) {
  const uint8_t* record = FindRecord(set.exceptions, set.exception_offsets,
                                     set.exception_count, lowercase,
                                     lowercase_len);
  *matched = record != nullptr;
  if (!record) return 0;
  const size_t plain_len = record[0];
  const size_t hyphenated_len = record[1];
  const uint8_t* p = record + 2 + plain_len;
  const uint8_t* end = p + hyphenated_len;
  size_t letters = 0;
  size_t found = 0;
  while (p < end) {
    int bytes = 0;
    const uint32_t u = Utf8Utils::getNextCharUnicode(p, end, bytes);
    if (bytes == 0) break;
    if (u == '-') {
      if (letters >= set.left_min && letters + set.right_min <= word_count &&
          found < capacity) {
        break_offsets[found++] = source_offsets[letters];
      }
    } else {
      ++letters;
    }
    p += bytes;
  }
  return found;
}

}  // namespace

size_t FindHyphenationPoints(const uint8_t* word, size_t len,
                             size_t* break_offsets, size_t capacity) {
  if (!word || !break_offsets || capacity == 0 || len == 0 ||
      len > kMaxWordChars * 4) {
    return 0;
  }

  const auto surrounding_punctuation = [](uint32_t u) {
    if (u > 0x20 && u < 0x7F) {
      const bool alphanumeric = (u >= '0' && u <= '9') ||
                                (u >= 'A' && u <= 'Z') ||
                                (u >= 'a' && u <= 'z');
      return !alphanumeric && u != '-';
    }
    return u == 0x00A1 || u == 0x00AB || u == 0x00BB || u == 0x00BF ||
           (u >= 0x2018 && u <= 0x201F) || u == 0x2026 || u == 0x2039 ||
           u == 0x203A;
  };

  uint32_t letters[kMaxWordChars];
  size_t source_offsets[kMaxWordChars + 1];
  size_t token_count = 0;
  size_t offset = 0;
  source_offsets[0] = 0;
  while (offset < len) {
    int bytes = 0;
    const uint32_t u = Utf8Utils::getNextCharUnicode(word + offset,
                                                     word + len, bytes);
    if (bytes == 0 || token_count == kMaxWordChars) return 0;
    letters[token_count++] = u;
    offset += static_cast<size_t>(bytes);
    source_offsets[token_count] = offset;
  }

  size_t first = 0;
  size_t last = token_count;
  while (first < last && surrounding_punctuation(letters[first])) ++first;
  while (last > first && surrounding_punctuation(letters[last - 1])) --last;

  size_t count = 0;
  bool has_upper = false;
  bool has_lower = false;
  Script script = Script::kNone;
  for (size_t i = first; i < last; ++i) {
    const uint32_t u = letters[i];
    const Script current = CharScript(u);
    if (current == Script::kNone) return 0;
    if (script == Script::kNone) {
      script = current;
    } else if (script != current) {
      return 0;
    }
    has_upper = has_upper || IsUpper(u);
    has_lower = has_lower || !IsUpper(u);
    letters[count++] = Lower(u);
  }
  if (count == 0 || (has_upper && !has_lower)) return 0;

  const HyphenationPatternSet& set = script == Script::kCyrillic
                                         ? kRussianHyphenation
                                         : kEnglishHyphenation;
  if (count < static_cast<size_t>(set.left_min + set.right_min)) return 0;

  uint8_t lowercase[kMaxWordChars * 4];
  size_t lowercase_len = 0;
  for (size_t i = 0; i < count; ++i) {
    lowercase_len += AppendUtf8(letters[i], lowercase + lowercase_len);
  }
  bool exception = false;
  const size_t exception_points = ExceptionPoints(
      set, lowercase, lowercase_len, count, source_offsets + first,
      break_offsets, capacity, &exception);
  if (exception) return exception_points;

  uint8_t encoded[kMaxEncodedBytes];
  size_t encoded_offsets[kMaxPaddedChars + 1];
  encoded_offsets[0] = 0;
  size_t encoded_len = AppendUtf8('.', encoded);
  encoded_offsets[1] = encoded_len;
  for (size_t i = 0; i < count; ++i) {
    encoded_len += AppendUtf8(letters[i], encoded + encoded_len);
    encoded_offsets[i + 2] = encoded_len;
  }
  encoded_len += AppendUtf8('.', encoded + encoded_len);
  encoded_offsets[count + 2] = encoded_len;
  const size_t padded_count = count + 2;

  uint8_t points[kMaxPaddedChars + 1] = {};
  for (size_t start = 0; start < padded_count; ++start) {
    const size_t limit = std::min(
        padded_count, start + static_cast<size_t>(set.max_pattern_chars));
    for (size_t end = start + 1; end <= limit; ++end) {
      const size_t key_len = encoded_offsets[end] - encoded_offsets[start];
      const uint8_t* pattern = FindRecord(
          set.patterns, set.pattern_offsets, set.pattern_count,
          encoded + encoded_offsets[start], key_len);
      if (!pattern) continue;
      const uint8_t* weights = pattern + 2 + pattern[0];
      const size_t weight_count = pattern[1];
      for (size_t i = 0; i < weight_count; ++i) {
        points[start + i] = std::max(points[start + i], weights[i]);
      }
    }
  }

  size_t found = 0;
  for (size_t split = set.left_min;
       split + set.right_min <= count && found < capacity; ++split) {
    if (points[split + 1] & 1) {
      break_offsets[found++] = source_offsets[first + split];
    }
  }
  return found;
}

}  // namespace book
}  // namespace reader
