#include "ui/pages/language_picker_page.h"

#include <M5Unified.h>

#include <string>

#include "app/app_context.h"
#include "core/i18n.h"
#include "ui/widgets/controls.h"

namespace reader {
namespace ui {

void LanguagePickerPage::draw(app::AppContext& ctx, LGFX_Sprite& canvas) {
  UiPainter& p = ctx.painter();
  canvas.fillScreen(TFT_WHITE);

  const int fs = p.font_size();
  const int screen_w = canvas.width();
  const core::Language languages[3] = {
      core::Language::kEnglish, core::Language::kRussian,
      core::Language::kChinese};

  const std::string title = core::LanguagePickerTitle();
  std::string preload = title;
  for (const core::Language language : languages) {
    preload += core::LanguageName(language);
  }
  p.Prepare(preload);

  p.Text(title, screen_w / 2 - p.Width(title) / 2, fs * 4);

  const int button_w = screen_w - 160;
  const int button_h = fs * 3;
  const int gap = fs;
  const int top = fs * 8;
  for (int i = 0; i < 3; ++i) {
    buttons_[i] = Rect{(screen_w - button_w) / 2, top + i * (button_h + gap),
                       button_w, button_h};
    DrawButton(p, buttons_[i], core::LanguageName(languages[i]));
  }
}

app::Nav LanguagePickerPage::handleEvent(const app::Event& msg,
                                         app::AppContext& ctx) {
  if (msg.type != app::EventType::kTap) return app::Nav::Stay();
  const core::Language languages[3] = {
      core::Language::kEnglish, core::Language::kRussian,
      core::Language::kChinese};
  for (int i = 0; i < 3; ++i) {
    if (!buttons_[i].Contains(msg.tap.x, msg.tap.y)) continue;
    core::SetLanguage(languages[i]);
    ctx.settings.language_set = true;
    ctx.SaveSettings();
    return app::Nav::Root(State::BOOKSHELF);
  }
  return app::Nav::Stay();
}

}  // namespace ui
}  // namespace reader
