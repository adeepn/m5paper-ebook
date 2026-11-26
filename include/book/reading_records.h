#ifndef EXPERIMENTAL_USERS_ZHENGSHUYU_READER_INCLUDE_BOOK_READING_RECORDS_H_
#define EXPERIMENTAL_USERS_ZHENGSHUYU_READER_INCLUDE_BOOK_READING_RECORDS_H_

// Per-book files in /configs/ use the book path relative to /books. Root books
// keep "<book file>.cfg"/".idx"/".epc"/".toc"; nested books use bounded,
// FAT-safe hashed names in the reserved /configs/nested/ namespace.

#include <cstdint>
#include <string>

namespace reader {
namespace book {

struct ExpiredRecordsUsage {
  int files = 0;
  uint64_t bytes = 0;
};

// Scans /configs/ for orphaned per-book sidecar files whose book is no longer
// in /books/.
ExpiredRecordsUsage ScanExpiredReadingRecords();

// Deletes the orphaned sidecar files of books no longer in /books/. Returns the
// number of files deleted.
int RemoveExpiredReadingRecords();

// First line of the file at `path` (SD path), without leading/trailing spaces
// and line ending, of any length; "" if the file is missing or empty.
std::string ReadFirstLineTrimmed(const std::string& path);

// Clears the reading progress (.cfg) of `relative_path` (under /books/), keeping
// its page index (.idx). Also clears global.cfg and boot_to_reader.flag if
// they point to this book.
bool ClearBookReadingRecord(const std::string& relative_path);

// Deletes /books/`relative_path` along with its per-book sidecars, and clears
// global.cfg and boot_to_reader.flag if they point to this book.
bool DeleteBookFiles(const std::string& relative_path);

}  // namespace book
}  // namespace reader

#endif  // EXPERIMENTAL_USERS_ZHENGSHUYU_READER_INCLUDE_BOOK_READING_RECORDS_H_
