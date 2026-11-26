#ifndef EXPERIMENTAL_USERS_ZHENGSHUYU_READER_INCLUDE_CORE_I18N_H_
#define EXPERIMENTAL_USERS_ZHENGSHUYU_READER_INCLUDE_CORE_I18N_H_

// UI localization: every user-visible string has a Str id and an
// English / Russian / Chinese text in src/core/i18n.cpp. The Chinese texts
// are the original firmware literals. English is the default language.

#include <cstdint>
#include <initializer_list>
#include <string>

namespace reader {
namespace core {

enum class Language : uint8_t { kEnglish = 0, kRussian = 1, kChinese = 2 };
constexpr int kLanguageCount = 3;

enum class Str : uint16_t {
  // Common buttons and prompts.
  kBack,
  kCancel,
  kOk,
  kDelete,
  kOn,
  kOff,
  kLoading,
  kCleaning,
  kOperationFailed,
  kDeleteFailed,
  kCannotOpenBook,
  kNoSdCard,
  kNoSdCardRetry,

  // Bookshelf.
  kBookshelf,
  kSortBy,
  kSortRecentRead,
  kSortTitle,
  kSortProgress,
  kSortRecentImport,
  kLastRead,
  kStatusLastFinished,
  kStatusFinished,
  kStatusUnread,
  kNoBooks,
  kFolder,
  kFontMissing,
  kFontMissingUpload,
  kDeleteBookTitle,
  kDeleteBookFmt,  // {0} = book name.
  kDeleteBookWarning,
  kCannotUndo,
  kClearReadingRecord,

  // Navigation shared by several pages.
  kPrevPage,
  kNextPage,
  kTransfer,
  kSettings,
  kSleep,
  kToc,
  kJump,

  // System settings.
  kSystemSettings,
  kReadingSettings,
  kUiFont,
  kBuiltin,
  kSleepMode,
  kSleepLight,
  kSleepDeep,
  kLockWallpaper,
  kSelect,
  kNotSelected,
  kExpiredRecords,
  kClean,
  kFontCache,
  kUserGuide,
  kGuideRead,
  kCleanFontCache,
  kNoUnusedCaches,
  kCachesInUseKept,
  kDeleteUnusedCachesFmt,  // {0} = file count.
  kTotalBytesFmt,          // {0} = formatted size.

  // Layout settings.
  kLayoutSettings,
  kControlsSettings,
  kBodyFont,
  kBodyFontSize,
  kFixed,
  kReadingDirection,
  kLineSpacing,
  kLineSpacingRange,
  kMargin,
  kParagraphIndent,
  kLineUnderline,
  kJustify,
  kHyphenate,

  // Controls settings.
  kFullRefreshInterval,
  kAutoTurnSeconds,
  kPagesValueFmt,    // {0} = page count.
  kSecondsValueFmt,  // {0} = seconds.
  kAutoTurn,
  kAutoTurnShort,
  kTapZones,
  kTapLayoutColumns,
  kTapLayoutGrid,
  kSwipeSettings,
  kWheelDirection,
  kWheelNormal,
  kWheelInverted,
  kBluetooth,
  kNotConnected,
  kBluetoothUnsupported,
  kTapZoneHint,
  kResetDefaults,
  kMenu,
  kFullRefresh,
  kNone,
  kSwipeLeft,
  kSwipeRight,
  kSwipeUp,
  kSwipeDown,

  // Reader.
  kAutoTurnOnFmt,  // {0} = seconds.
  kAutoTurnOff,
  kTocEmpty,
  kJumpByPage,
  kJumpByPercent,
  kUserGuidePageFmt,  // {0} = page, {1} = total pages.

  // Image picker.
  kImageDecodeFailed,
  kNoImages,
  kCurrentSelection,
  kSetLockScreen,

  // Book session.
  kOpeningFmt,  // {0} = book name.
  kParsingFmt,  // {0} = book name.
  kFileEmptyOrReadFailed,
  kBodyPreviewSample,

  // Power service.
  kSleepEntered,
  kWakeLight,
  kWakeDeep,

  // WiFi transfer.
  kTransferTitle,
  kTransferGuideTitle,
  kTransferStep1,
  kTransferSsid,
  kTransferPassword,
  kTransferStep2,
  kTransferStep3,
  kTransferStop,

  // Full user guide text (paged by UserGuidePage).
  kUserGuideText,

  kCount
};

// Text of `id` in the current language. The pointer stays valid until the
// language changes.
const char* Tr(Str id);
// Tr(id) with each {0}, {1}, ... replaced by the matching argument.
std::string TrFmt(Str id, std::initializer_list<std::string> args);

void SetLanguage(Language language);
Language CurrentLanguage();

// "en" / "ru" / "zh".
const char* LanguageCode(Language language);
// Unknown codes fall back to English.
Language ParseLanguage(const std::string& code);
// Language name in that language: English / Русский / 中文.
const char* LanguageName(Language language);
// Fixed trilingual label of the language selector (never translated).
const char* LanguagePickerTitle();

}  // namespace core
}  // namespace reader

#endif  // EXPERIMENTAL_USERS_ZHENGSHUYU_READER_INCLUDE_CORE_I18N_H_
