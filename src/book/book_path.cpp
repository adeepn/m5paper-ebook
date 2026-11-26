#include "book/book_path.h"

#include <cstddef>
#include <cstdint>

namespace reader {
namespace book {
namespace {

// Leaves ample room for the longest sidecar suffix (".epc.tmp", 8 bytes)
// below FatFS's 255-character LFN component limit. Generated nested stems are
// ASCII-only, so byte and character limits are identical.
constexpr size_t kMaxNestedConfigStemBytes = 200;

uint64_t HashRelativePath(const std::string& relative_path) {
  uint64_t hash = 14695981039346656037ull;
  for (const unsigned char ch : relative_path) {
    hash ^= ch;
    hash *= 1099511628211ull;
  }
  return hash;
}

std::string ReadableSuffix(const std::string& relative_path) {
  const size_t slash = relative_path.find_last_of('/');
  const std::string basename = relative_path.substr(slash + 1);
  std::string suffix;
  suffix.reserve(basename.size());
  for (const unsigned char ch : basename) {
    const bool fat_invalid =
        ch < 32 || ch >= 127 || ch == '"' || ch == '*' || ch == '/' ||
        ch == ':' || ch == '<' || ch == '>' || ch == '?' || ch == '\\' ||
        ch == '|';
    suffix.push_back(fat_invalid ? '_' : static_cast<char>(ch));
  }
  return suffix.empty() ? "book" : suffix;
}

}  // namespace

std::string BookRelativePath(const std::string& book_path) {
  constexpr char kBooksPrefix[] = "/books/";
  if (book_path.compare(0, sizeof(kBooksPrefix) - 1, kBooksPrefix) == 0) {
    return book_path.substr(sizeof(kBooksPrefix) - 1);
  }
  if (!book_path.empty() && book_path[0] == '/') {
    const size_t slash = book_path.find_last_of('/');
    return book_path.substr(slash + 1);
  }
  return book_path;
}

std::string BookConfigStem(const std::string& book_path) {
  const std::string relative_path = BookRelativePath(book_path);
  if (relative_path.find('/') == std::string::npos) return relative_path;

  constexpr char kHex[] = "0123456789abcdef";
  const uint64_t hash = HashRelativePath(relative_path);
  std::string stem = "~";
  for (int shift = 60; shift >= 0; shift -= 4) {
    stem.push_back(kHex[(hash >> shift) & 0x0F]);
  }
  stem.push_back('-');

  const std::string suffix = ReadableSuffix(relative_path);
  const size_t available = kMaxNestedConfigStemBytes - stem.size();
  if (suffix.size() <= available) {
    stem += suffix;
  } else {
    // Keep the book extension recognizable when truncating a long basename.
    const size_t dot = suffix.find_last_of('.');
    if (dot != std::string::npos && dot != 0 && suffix.size() - dot <= 8) {
      const std::string extension = suffix.substr(dot);
      stem.append(suffix, 0, available - extension.size());
      stem += extension;
    } else {
      stem.append(suffix, 0, available);
    }
  }
  // Root sidecars are files directly in /configs with a mandatory extension.
  // A dedicated subdirectory cannot alias any of those preserved filenames.
  return "nested/" + stem;
}

std::string BookConfigPath(const std::string& book_path,
                           const std::string& extension) {
  return "/configs/" + BookConfigStem(book_path) + extension;
}

bool IsValidBookRelativePath(const std::string& relative_path) {
  if (relative_path.empty() || relative_path.front() == '/' ||
      relative_path.back() == '/' ||
      relative_path.find('\\') != std::string::npos ||
      relative_path.find('|') != std::string::npos) {
    return false;
  }
  size_t begin = 0;
  while (begin < relative_path.size()) {
    const size_t end = relative_path.find('/', begin);
    const std::string component = relative_path.substr(begin, end - begin);
    if (component.empty() || component == "." || component == "..") {
      return false;
    }
    if (end == std::string::npos) break;
    begin = end + 1;
  }
  return true;
}

}  // namespace book
}  // namespace reader
