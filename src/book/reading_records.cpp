#include "book/reading_records.h"

#include <dirent.h>
#include <esp32-hal-log.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_set>
#include <vector>

#include "book/book_path.h"
#include "core/sd_path.h"
#include "hal/storage.h"

namespace reader {
namespace book {
namespace {

// No trailing '/': this FatFS build (FF_FS_RPATH = 0) rejects directory
// paths that end in a separator, so opendir() would fail.
constexpr int kMaxFolderDepth = 4;
constexpr size_t kMaxEntriesPerFolder = 256;
constexpr size_t kMaxActiveBooks = 1024;
constexpr size_t kMaxConfigEntries = 2048;

bool EndsWith(const std::string& s, const char* suffix) {
  const std::string tail = suffix;
  return s.size() >= tail.size() &&
         s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

bool IsSupportedBookName(const std::string& name) {
  const char* const extensions[] = {".txt", ".epub"};
  for (const char* extension : extensions) {
    const size_t length = std::strlen(extension);
    if (name.size() < length) continue;
    const size_t offset = name.size() - length;
    bool matches = true;
    for (size_t i = 0; i < length; ++i) {
      char ch = name[offset + i];
      if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
      if (ch != extension[i]) matches = false;
    }
    if (matches) return true;
  }
  return false;
}

}  // namespace

std::string ReadFirstLineTrimmed(const std::string& path) {
  FILE* f = fopen(path.c_str(), "r");
  if (!f) return "";
  // Relative book paths across nested folders can exceed any fixed buffer:
  // read the whole first line.
  std::string line;
  char buf[128];
  while (fgets(buf, sizeof(buf), f)) {
    line += buf;
    if (line.back() == '\n') break;
  }
  fclose(f);
  const size_t begin = line.find_first_not_of(" \t");
  if (begin == std::string::npos) return "";
  const size_t end = line.find_last_not_of(" \t\r\n");
  return line.substr(begin, end - begin + 1);
}

namespace {

void ClearLastReadIfMatches(const std::string& relative_path) {
  const std::string global_cfg = core::SdPath("/configs/global.cfg");
  const std::string last = ReadFirstLineTrimmed(global_cfg);
  if (last == "/books/" + relative_path || last == relative_path) {
    unlink(global_cfg.c_str());
    unlink(core::SdPath("/configs/boot_to_reader.flag").c_str());
  }
}

struct ActiveBookScan {
  std::unordered_set<std::string> config_stems;
  bool complete = true;
};

void ScanBooksFolder(const std::string& relative_folder, int depth,
                     ActiveBookScan* scan) {
  if (!scan->complete) return;
  const std::string relative_dir =
      relative_folder.empty() ? "/books" : "/books/" + relative_folder;
  DIR* dir = opendir(core::SdPath(relative_dir).c_str());
  if (dir == nullptr) {
    if (errno != ENOENT || !relative_folder.empty()) scan->complete = false;
    if (errno != ENOENT) {
      log_e("records: cannot open %s (errno %d)", relative_dir.c_str(), errno);
    }
    return;
  }

  size_t entries_read = 0;
  while (entries_read < kMaxEntriesPerFolder) {
    struct dirent* entry = readdir(dir);
    if (entry == nullptr) break;
    ++entries_read;
    const std::string name = entry->d_name;
    if (name.empty() || name[0] == '.') continue;
    const std::string relative_path =
        relative_folder.empty() ? name : relative_folder + "/" + name;
    struct stat st;
    if (stat(core::SdPath("/books/" + relative_path).c_str(), &st) != 0) {
      if (errno != ENOENT) scan->complete = false;
      continue;
    }
    if (S_ISDIR(st.st_mode)) {
      if (depth >= kMaxFolderDepth) {
        scan->complete = false;
      } else {
        ScanBooksFolder(relative_path, depth + 1, scan);
      }
    } else if (S_ISREG(st.st_mode) && IsSupportedBookName(name)) {
      if (scan->config_stems.size() >= kMaxActiveBooks) {
        scan->complete = false;
      } else {
        scan->config_stems.insert(BookConfigStem(relative_path));
      }
    }
    if (!scan->complete) break;
  }
  if (entries_read >= kMaxEntriesPerFolder) scan->complete = false;
  closedir(dir);
}

struct ExpiredRecordFile {
  std::string path;
  uint64_t bytes;
};

bool CollectConfigCandidates(const std::string& relative_dir,
                             const ActiveBookScan& scan,
                             std::vector<std::string>* candidates,
                             size_t* entries_read) {
  const std::string logical_dir = "/configs" + relative_dir;
  DIR* dir = opendir(core::SdPath(logical_dir).c_str());
  if (dir == nullptr) {
    if (errno != ENOENT) {
      log_e("records: cannot open %s (errno %d)", logical_dir.c_str(), errno);
      return false;
    }
    return true;
  }

  // Collect first: deleting while iterating confuses FatFS readdir.
  while (*entries_read < kMaxConfigEntries) {
    struct dirent* entry = readdir(dir);
    if (entry == nullptr) break;
    ++(*entries_read);
    const std::string name = entry->d_name;
    // Global settings, not per-book records.
    if (relative_dir.empty() &&
        (name == "global.cfg" || name == "settings.cfg")) {
      continue;
    }
    size_t suffix_len = 0;
    if (EndsWith(name, ".epc.tmp") || EndsWith(name, ".toc.tmp")) {
      suffix_len = 8;
    } else if (EndsWith(name, ".cfg") || EndsWith(name, ".idx") ||
               EndsWith(name, ".epc") || EndsWith(name, ".toc")) {
      suffix_len = 4;
    } else {
      continue;
    }
    const std::string config_name = relative_dir.empty()
                                        ? name
                                        : relative_dir.substr(1) + "/" + name;
    const std::string book =
        config_name.substr(0, config_name.size() - suffix_len);
    if (scan.config_stems.find(book) == scan.config_stems.end()) {
      candidates->push_back(config_name);
    }
  }
  const bool complete = *entries_read < kMaxConfigEntries;
  closedir(dir);
  return complete;
}

std::vector<ExpiredRecordFile> CollectExpiredRecordFiles() {
  std::vector<ExpiredRecordFile> expired;

  ActiveBookScan scan;
  ScanBooksFolder("", 0, &scan);
  if (!scan.complete) {
    log_w("records: book scan limits reached; cleanup skipped");
    return expired;
  }

  std::vector<std::string> candidates;
  size_t entries_read = 0;
  if (!CollectConfigCandidates("", scan, &candidates, &entries_read) ||
      !CollectConfigCandidates("/nested", scan, &candidates, &entries_read)) {
    log_w("records: config scan failed or limit reached; cleanup skipped");
    return expired;
  }

  const std::string configs_dir_path = core::SdPath("/configs");
  expired.reserve(candidates.size());
  for (const std::string& name : candidates) {
    const std::string path = configs_dir_path + "/" + name;
    struct stat st;
    // Skip directories that happen to match the pattern.
    if (stat(path.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) continue;
    expired.push_back({path, static_cast<uint64_t>(st.st_size)});
  }
  return expired;
}

}  // namespace

ExpiredRecordsUsage ScanExpiredReadingRecords() {
  ExpiredRecordsUsage usage;
  const std::vector<ExpiredRecordFile> expired = CollectExpiredRecordFiles();
  usage.files = static_cast<int>(expired.size());
  for (const ExpiredRecordFile& file : expired) {
    usage.bytes += file.bytes;
  }
  log_i("records: %d expired files (%u KB)", usage.files,
        static_cast<unsigned>(usage.bytes / 1024));
  return usage;
}

int RemoveExpiredReadingRecords() {
  const std::vector<ExpiredRecordFile> expired = CollectExpiredRecordFiles();
  int removed = 0;
  for (const ExpiredRecordFile& file : expired) {
    if (unlink(file.path.c_str()) == 0) {
      log_i("records: removed %s", file.path.c_str());
      ++removed;
    }
  }
  log_i("records: removed %d of %u expired files", removed,
        static_cast<unsigned>(expired.size()));
  return removed;
}

bool ClearBookReadingRecord(const std::string& relative_path) {
  if (!IsValidBookRelativePath(relative_path)) return false;
  const std::string cfg = core::SdPath(BookConfigPath(relative_path, ".cfg"));
  if (unlink(cfg.c_str()) != 0 && errno != ENOENT) {
    hal::ReportSdError();
    return false;
  }
  ClearLastReadIfMatches(relative_path);
  return true;
}

bool DeleteBookFiles(const std::string& relative_path) {
  if (!IsValidBookRelativePath(relative_path)) return false;
  const std::string book_path = core::SdPath("/books/" + relative_path);
  if (unlink(book_path.c_str()) != 0) {
    if (errno != ENOENT) hal::ReportSdError();
    return false;
  }
  static const char* const kSidecars[] = {".cfg", ".idx",     ".epc",
                                          ".toc", ".epc.tmp", ".toc.tmp"};
  for (const char* ext : kSidecars) {
    const std::string sidecar = core::SdPath(BookConfigPath(relative_path, ext));
    if (unlink(sidecar.c_str()) != 0 && errno != ENOENT) hal::ReportSdError();
  }
  ClearLastReadIfMatches(relative_path);
  return true;
}

}  // namespace book
}  // namespace reader
