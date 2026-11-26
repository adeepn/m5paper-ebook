// Build: c++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/book/book_path.cpp test/host/book_path_test.cpp -o test/host/book_path_test && test/host/book_path_test

#include "book/book_path.h"

#include <cstring>
#include <iostream>
#include <string>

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

bool StartsWith(const std::string& value, const std::string& prefix) {
  return value.compare(0, prefix.size(), prefix) == 0;
}

bool EndsWith(const std::string& value, const std::string& suffix) {
  return value.size() >= suffix.size() &&
         value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}

std::string FilenameOf(const std::string& path) {
  const size_t slash = path.find_last_of('/');
  return path.substr(slash == std::string::npos ? 0 : slash + 1);
}

bool IsFatSafeGeneratedName(const std::string& name) {
  if (name.empty() || name.back() == ' ' || name.back() == '.') return false;
  for (const unsigned char ch : name) {
    if (ch < 32 || ch >= 127 ||
        std::strchr("\"*/:<>?\\|", static_cast<int>(ch)) != nullptr) {
      return false;
    }
  }
  return true;
}

}  // namespace

int main() {
  using reader::book::BookConfigPath;
  using reader::book::BookConfigStem;
  using reader::book::BookRelativePath;
  using reader::book::IsValidBookRelativePath;

  CheckEq(BookRelativePath("/books/a.epub"), "a.epub", "root identity");
  CheckEq(BookRelativePath("a.epub"), "a.epub", "legacy bare identity");
  CheckEq(BookRelativePath("/books/Series/Sub/c.epub"), "Series/Sub/c.epub",
          "nested identity");
  CheckEq(BookRelativePath("/user_guide.txt"), "user_guide.txt",
          "non-books legacy identity");
  CheckEq(BookRelativePath("Series/Sub/c.epub"), "Series/Sub/c.epub",
          "already relative identity");

  CheckEq(BookConfigStem("/books/a.epub"), "a.epub", "root config unchanged");
  CheckEq(BookConfigPath("/books/a.epub", ".cfg"), "/configs/a.epub.cfg",
          "root config path unchanged");
  CheckEq(BookConfigPath("/books/Series/Sub/c.epub", ".idx"),
          "/configs/nested/~8310ba84ae2780d1-c.epub.idx",
          "stable nested index path");
  const std::string utf8_toc =
      BookConfigPath("Перумов/01 Алмазный меч….epub", ".toc");
  Check(StartsWith(utf8_toc, "/configs/nested/~88ffe1f09e414287-"),
        "UTF-8 path hash and namespace");
  Check(EndsWith(utf8_toc, ".epub.toc"), "UTF-8 readable extension");
  Check(BookConfigStem("/books/One/x.epub") !=
            BookConfigStem("/books/Two/x.epub"),
        "same basename has separate state");

  const std::string colliding_root_name = "~8310ba84ae2780d1-c.epub";
  const std::string colliding_root_path =
      BookConfigPath("/books/" + colliding_root_name, ".cfg");
  const std::string nested_path =
      BookConfigPath("/books/Series/Sub/c.epub", ".cfg");
  CheckEq(colliding_root_path, "/configs/~8310ba84ae2780d1-c.epub.cfg",
          "hash-like root filename remains unchanged");
  CheckEq(nested_path, "/configs/nested/~8310ba84ae2780d1-c.epub.cfg",
          "nested state uses reserved namespace");
  Check(colliding_root_path != nested_path,
        "root filename cannot collide with nested state");

  const std::string short_stem = BookConfigStem("/books/Series/Sub/c.epub");
  Check(IsFatSafeGeneratedName(FilenameOf(short_stem)),
        "nested filename is FAT-safe");
  Check(short_stem.find('|') == std::string::npos,
        "nested stem contains no FAT-invalid bar");

  const std::string long_path =
      std::string(130, 'a') + "/" + std::string(130, 'b') + "/" +
      std::string(130, 'c') + ".epub";
  const std::string long_stem = BookConfigStem(long_path);
  const std::string longest_sidecar = BookConfigPath(long_path, ".epc.tmp");
  Check(FilenameOf(long_stem).size() <= 200, "nested filename has a fixed bound");
  Check(FilenameOf(longest_sidecar).size() <= 255,
        "longest sidecar fits FAT component limit");
  Check(EndsWith(long_stem, ".epub"), "truncation preserves book extension");
  Check(IsFatSafeGeneratedName(FilenameOf(long_stem)),
        "long nested filename is FAT-safe");
  CheckEq(long_stem, BookConfigStem(long_path), "long-path hash is stable");
  Check(long_stem != BookConfigStem(std::string(130, 'a') + "/" +
                                    std::string(130, 'b') + "/" +
                                    std::string(130, 'd') + ".epub"),
        "truncated readable suffix retains path hash distinction");

  Check(IsValidBookRelativePath("a.epub"), "valid root book");
  Check(IsValidBookRelativePath("Series/Sub/c.epub"), "valid nested book");
  Check(IsValidBookRelativePath(long_path), "valid long nested book");
  Check(!IsValidBookRelativePath(""), "reject empty path");
  Check(!IsValidBookRelativePath("/a.epub"), "reject absolute path");
  Check(!IsValidBookRelativePath("Series/"), "reject trailing slash");
  Check(!IsValidBookRelativePath("Series//c.epub"), "reject empty component");
  Check(!IsValidBookRelativePath("../c.epub"), "reject parent component");
  Check(!IsValidBookRelativePath("Series/./c.epub"), "reject current component");
  Check(!IsValidBookRelativePath("Series\\c.epub"), "reject backslash");
  Check(!IsValidBookRelativePath("Series|c.epub"), "reject FAT-invalid bar");

  if (failures != 0) return 1;
  std::cout << "book_path_test: all checks passed\n";
  return 0;
}
