#pragma once

#include <cstddef>
#include <cstdint>

namespace reader {
namespace book {

constexpr size_t kMaxHyphenationWordChars = 128;

// Finds Liang hyphenation points in one Cyrillic or Latin word, ignoring
// surrounding punctuation. Returned byte offsets are sorted, point between
// UTF-8 characters, and include any leading punctuation in the original input.
// The input and output buffers stay caller-owned; lookup uses only flash tables
// and fixed-size stack storage. Digits, all-caps words, mixed scripts, internal
// punctuation, and very long words produce no points. An empty result can also
// be an upstream exception.
size_t FindHyphenationPoints(const uint8_t* word, size_t len,
                             size_t* break_offsets, size_t capacity);

}  // namespace book
}  // namespace reader
