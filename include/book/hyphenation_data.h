#pragma once

#include <cstddef>
#include <cstdint>

namespace reader {
namespace book {

struct HyphenationPatternSet {
  const uint8_t* patterns;
  const uint32_t* pattern_offsets;
  size_t pattern_count;
  const uint8_t* exceptions;
  const uint32_t* exception_offsets;
  size_t exception_count;
  uint8_t left_min;
  uint8_t right_min;
  uint8_t max_pattern_chars;
};

extern const HyphenationPatternSet kRussianHyphenation;
extern const HyphenationPatternSet kEnglishHyphenation;

}  // namespace book
}  // namespace reader
