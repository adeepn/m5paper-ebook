#ifndef EXPERIMENTAL_USERS_ZHENGSHUYU_READER_INCLUDE_BOOK_BOOK_PATH_H_
#define EXPERIMENTAL_USERS_ZHENGSHUYU_READER_INCLUDE_BOOK_BOOK_PATH_H_

#include <string>

namespace reader {
namespace book {

// Identity used by bookshelf and per-book state. Paths below /books retain
// their folder components; non-/books absolute paths retain legacy basename
// behavior (for example /user_guide.txt).
std::string BookRelativePath(const std::string& book_path);

// Per-book key relative to /configs. Root-book names are unchanged. Nested
// books use the reserved nested/ directory and a stable hash of the full
// relative path plus a bounded FAT-safe readable suffix.
std::string BookConfigStem(const std::string& book_path);
std::string BookConfigPath(const std::string& book_path,
                           const std::string& extension);

bool IsValidBookRelativePath(const std::string& relative_path);

}  // namespace book
}  // namespace reader

#endif  // EXPERIMENTAL_USERS_ZHENGSHUYU_READER_INCLUDE_BOOK_BOOK_PATH_H_
