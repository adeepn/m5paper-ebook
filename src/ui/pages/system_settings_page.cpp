#include "ui/pages/system_settings_page.h"

#include <M5Unified.h>

#include <algorithm>
#include <string>
#include <vector>

#include "app/app_context.h"
#include "book/reading_records.h"
#include "core/i18n.h"
#include "core/perf_trace.h"
#include "core/version.h"
#include "fonts/font_manager.h"
#include "ui/text_renderer.h"
#include "ui/widgets/bars.h"
#include "ui/widgets/controls.h"

namespace reader {
namespace ui {

namespace {

int IndexOf(const std::vector<std::string>& options, const std::string& value) {
  for (size_t i = 0; i < options.size(); ++i) {
    if (options[i] == value) return static_cast<int>(i);
  }
  return 0;
}

Rect RightButton(UiPainter& p, const Rect& row, const std::string& label) {
  const int fs = p.font_size();
  p.Prepare(label);
  const int w = std::max(fs * 3, p.Width(label) + fs);
  const int h = static_cast<int>(fs * 1.8f);
  return Rect{row.right() - kRowPaddingX - w, row.center_y() - h / 2, w, h};
}

Rect RowBand(const Rect& button, const Rect& row) {
  return Rect{button.x, row.y, button.w, row.h};
}

// Row label ellipsized so it ends half a glyph before limit_x (the start of
// a value drawn further right in the same row).
void DrawRowLabelBefore(UiPainter& p, const Rect& row, const std::string& label,
                        int limit_x) {
  p.Prepare(label + "...");
  const int max_w = limit_x - p.font_size() / 2 - (row.x + kRowPaddingX);
  DrawRowLabel(p, row, Ellipsize(p.cache(), label, max_w));
}

}  // namespace

void SystemSettingsPage::enter(app::AppContext& ctx) {
  ui_font_options_ = {"builtin"};
  for (const auto& f : FontManager::scanAvailableFonts()) {
    if (PageFontCache::IsTtfPath(f)) ui_font_options_.push_back(f);
  }
  ui_font_index_ =
      IndexOf(ui_font_options_, ctx.fonts.EffectiveUiFontPath(ctx.settings));
  expired_records_ = book::ScanExpiredReadingRecords();
  cache_usage_ = fonts::ScanFontCaches(ctx.fonts.CachesInUse(ctx.settings));
  dialog_.Close();
}

void SystemSettingsPage::draw(app::AppContext& ctx, LGFX_Sprite& canvas) {
  PERF_SCOPE("SystemSettingsPage::draw");
  UiPainter& p = ctx.painter();
  const core::Settings& s = ctx.settings;
  canvas.fillScreen(TFT_WHITE);
  const int fs = p.font_size();
  const int screen_w = canvas.width();
  const int header_h = ctx.header_height();
  const int row_h = fs * 3;
  ctx.DrawHeader(core::Tr(core::Str::kSystemSettings));

  int top = header_h - 4;
  reading_row_ = Rect{0, top, screen_w, row_h};
  DrawRowLabel(p, reading_row_, core::Tr(core::Str::kReadingSettings));
  DrawArrow(canvas, screen_w - kRowPaddingX - fs / 2, reading_row_.center_y(),
            static_cast<int>(fs * 0.4f), /*right=*/true);
  top += row_h;

  const Rect font_row{0, top, screen_w, row_h};
  ui_font_row_.Draw(p, font_row, core::Tr(core::Str::kUiFont),
                    FontManager::displayName(ctx.fonts.EffectiveUiFontPath(s)),
                    ui_font_options_.size() > 1);
  top += row_h;

  sleep_row_.Draw(
      p, Rect{0, top, screen_w, row_h}, core::Tr(core::Str::kSleepMode),
      s.sleep_mode == core::SleepMode::kLight
          ? core::Tr(core::Str::kSleepLight)
          : core::Tr(core::Str::kSleepDeep),
      /*has_arrows=*/true);
  top += row_h;

  language_row_.Draw(p, Rect{0, top, screen_w, row_h}, "Language / 语言",
                     core::LanguageName(core::CurrentLanguage()),
                     /*has_arrows=*/true);
  top += row_h;

  const Rect lock_row{0, top, screen_w, row_h};
  const std::string lock_label = core::Tr(core::Str::kLockWallpaper);
  const std::string toggle_label =
      core::Tr(s.lock_screen_enabled ? core::Str::kOn : core::Str::kOff);
  p.Prepare(lock_label + toggle_label);
  p.Text(lock_label, kRowPaddingX, p.CenterY(lock_row.y, lock_row.h));
  const int toggle_h = static_cast<int>(fs * 1.8f);
  const int toggle_w =
      std::max(static_cast<int>(fs * 2.2f), p.Width(toggle_label) + fs);
  lock_toggle_ = Rect{kRowPaddingX + p.Width(lock_label) + fs / 2,
                      lock_row.center_y() - toggle_h / 2, toggle_w, toggle_h};
  DrawToggle(p, lock_toggle_, s.lock_screen_enabled);

  const Rect file_row{0, lock_row.y + static_cast<int>(row_h * 0.9f), screen_w,
                      static_cast<int>(row_h * 0.8f)};
  const Rect select = RightButton(p, file_row, core::Tr(core::Str::kSelect));
  DrawButton(p, select, core::Tr(core::Str::kSelect));
  wallpaper_button_ = RowBand(select, file_row);
  std::string file = s.lock_screen_path;
  const size_t slash = file.find_last_of('/');
  if (slash != std::string::npos) file = file.substr(slash + 1);
  if (file.empty()) file = core::Tr(core::Str::kNotSelected);
  p.Prepare(file + "...");
  const int file_x = kRowPaddingX + fs;
  p.Text(Ellipsize(p.cache(), file, select.x - fs / 2 - file_x), file_x,
         p.CenterY(file_row.y, file_row.h));
  canvas.drawFastHLine(kRowPaddingX, file_row.bottom(),
                       screen_w - 2 * kRowPaddingX, TFT_BLACK);
  top = file_row.bottom();

  const Rect clean_row{0, top, screen_w, row_h};
  const Rect clean = RightButton(p, clean_row, core::Tr(core::Str::kClean));
  DrawButton(p, clean, core::Tr(core::Str::kClean));
  clean_button_ = RowBand(clean, clean_row);
  const std::string expired_size = fonts::FormatBytes(expired_records_.bytes);
  p.Prepare(expired_size);
  const int expired_size_x = clean.x - fs / 2 - p.Width(expired_size);
  p.Text(expired_size, expired_size_x, p.CenterY(clean_row.y, clean_row.h));
  DrawRowLabelBefore(p, clean_row, core::Tr(core::Str::kExpiredRecords),
                     expired_size_x);
  top += row_h;

  const Rect cache_row{0, top, screen_w, row_h};
  const Rect cache_clean =
      RightButton(p, cache_row, core::Tr(core::Str::kClean));
  DrawButton(p, cache_clean, core::Tr(core::Str::kClean));
  cache_button_ = RowBand(cache_clean, cache_row);
  const std::string size = fonts::FormatBytes(cache_usage_.total_bytes);
  p.Prepare(size);
  const int size_x = cache_clean.x - fs / 2 - p.Width(size);
  p.Text(size, size_x, p.CenterY(cache_row.y, cache_row.h));
  DrawRowLabelBefore(p, cache_row, core::Tr(core::Str::kFontCache), size_x);
  top += row_h;

  const Rect guide_row{0, top, screen_w, row_h};
  DrawRowLabel(p, guide_row, core::Tr(core::Str::kUserGuide));
  const Rect guide = RightButton(p, guide_row, core::Tr(core::Str::kGuideRead));
  DrawButton(p, guide, core::Tr(core::Str::kGuideRead));
  guide_button_ = RowBand(guide, guide_row);
  const std::string version = std::string("v") + core::kFirmwareVersion;
  p.Prepare(version);
  p.Text(version, guide.x - fs / 2 - p.Width(version),
         p.CenterY(guide_row.y, guide_row.h));

  ctx.DrawBottomBar({core::Tr(core::Str::kTransfer),
                     core::Tr(core::Str::kBookshelf),
                     core::Tr(core::Str::kSleep)});
  dialog_.Draw(p);
}

void SystemSettingsPage::stepUiFont(app::AppContext& ctx, int delta) {
  const int count = static_cast<int>(ui_font_options_.size());
  if (count <= 1) return;
  ctx.ShowPrompt(core::Tr(core::Str::kLoading));
  ui_font_index_ = (ui_font_index_ + delta + count) % count;
  ctx.SetUiFontPath(ui_font_options_[ui_font_index_]);
  ctx.SaveSettings();
  ctx.DrawCurrentPage();
}

void SystemSettingsPage::stepLanguage(app::AppContext& ctx, int delta) {
  const int next =
      (static_cast<int>(core::CurrentLanguage()) + core::kLanguageCount +
       (delta < 0 ? -1 : 1)) %
      core::kLanguageCount;
  core::SetLanguage(static_cast<core::Language>(next));
  ctx.settings.language_set = true;
  ctx.SaveSettings();
  ctx.DrawCurrentPage();
}

app::Nav SystemSettingsPage::handleEvent(const app::Event& msg,
                                         app::AppContext& ctx) {
  if (msg.type != app::EventType::kTap) return app::Nav::Stay();
  const int x = msg.tap.x;
  const int y = msg.tap.y;

  if (dialog_.is_open()) {
    switch (dialog_.Press(x, y)) {
      case Dialog::Result::kConfirm:
        cleanFontCaches(ctx);
        break;
      case Dialog::Result::kCancel:
        dialog_.Close();
        ctx.DrawCurrentPage();
        break;
      case Dialog::Result::kNone:
        break;
    }
    return app::Nav::Stay();
  }

  const int footer_col =
      BottomBarHit(ctx.canvas(), ctx.footer_height(), /*count=*/3, x, y);
  if (footer_col == 0) return app::Nav::Root(State::TRANSFER);
  if (footer_col == 1) return app::Nav::Root(State::BOOKSHELF);
  if (footer_col == 2) return app::Nav::Push(State::SLEEP);
  if (reading_row_.Contains(x, y))
    return app::Nav::Push(State::READING_SETTINGS);
  if (const int delta = ui_font_row_.HitTest(x, y)) {
    stepUiFont(ctx, delta);
  } else if (sleep_row_.HitTest(x, y) != 0) {
    ctx.settings.sleep_mode = ctx.settings.sleep_mode == core::SleepMode::kLight
                                  ? core::SleepMode::kDeep
                                  : core::SleepMode::kLight;
    ctx.SaveSettings();
    ctx.DrawCurrentPage();
  } else if (const int delta = language_row_.HitTest(x, y)) {
    stepLanguage(ctx, delta);
  } else if (lock_toggle_.Contains(x, y)) {
    ctx.settings.lock_screen_enabled = !ctx.settings.lock_screen_enabled;
    ctx.SaveSettings();
    ctx.DrawCurrentPage();
  } else if (wallpaper_button_.Contains(x, y)) {
    return app::Nav::Push(State::IMAGE_PICKER);
  } else if (clean_button_.Contains(x, y)) {
    ctx.ShowPrompt(core::Tr(core::Str::kCleaning));
    book::RemoveExpiredReadingRecords();
    expired_records_ = book::ScanExpiredReadingRecords();
    ctx.DrawCurrentPage();
  } else if (cache_button_.Contains(x, y)) {
    askCleanFontCaches(ctx);
  } else if (guide_button_.Contains(x, y)) {
    return app::Nav::Push(State::USER_GUIDE);
  }
  return app::Nav::Stay();
}

void SystemSettingsPage::askCleanFontCaches(app::AppContext& ctx) {
  cache_usage_ = fonts::ScanFontCaches(ctx.fonts.CachesInUse(ctx.settings));
  if (cache_usage_.removable_files == 0) {
    dialog_.Open(core::Tr(core::Str::kCleanFontCache),
                 {core::Tr(core::Str::kNoUnusedCaches),
                  core::Tr(core::Str::kCachesInUseKept)},
                 core::Tr(core::Str::kOk),
                 /*cancel_label=*/"");
  } else {
    dialog_.Open(
        core::Tr(core::Str::kCleanFontCache),
        {core::TrFmt(core::Str::kDeleteUnusedCachesFmt,
                     {std::to_string(cache_usage_.removable_files)}),
         core::TrFmt(core::Str::kTotalBytesFmt,
                     {fonts::FormatBytes(cache_usage_.removable_bytes)}),
         core::Tr(core::Str::kCachesInUseKept)},
        core::Tr(core::Str::kDelete));
  }
  ctx.DrawCurrentPage();
}

void SystemSettingsPage::cleanFontCaches(app::AppContext& ctx) {
  const bool had_files = cache_usage_.removable_files > 0;
  dialog_.Close();
  if (had_files) {
    ctx.ShowPrompt(core::Tr(core::Str::kCleaning));
    const std::vector<std::string> in_use = ctx.fonts.CachesInUse(ctx.settings);
    fonts::RemoveUnusedFontCaches(in_use);
    cache_usage_ = fonts::ScanFontCaches(in_use);
  }
  ctx.DrawCurrentPage();
}

}  // namespace ui
}  // namespace reader
