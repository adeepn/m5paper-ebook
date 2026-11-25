#ifndef EXPERIMENTAL_USERS_ZHENGSHUYU_READER_INCLUDE_UI_PAGES_LANGUAGE_PICKER_PAGE_H_
#define EXPERIMENTAL_USERS_ZHENGSHUYU_READER_INCLUDE_UI_PAGES_LANGUAGE_PICKER_PAGE_H_

// First-run language picker, shown before the bookshelf when settings.cfg
// has no `language` key: the fixed trilingual title and one large button per
// language. A tap applies the language, saves settings and continues to the
// bookshelf. Skipped entirely without an SD card (see main.cpp).

#include "ui/page.h"
#include "ui/rect.h"

namespace reader {
namespace ui {

class LanguagePickerPage : public Page {
 public:
  void enter(app::AppContext& /*ctx*/) override {}
  void draw(app::AppContext& ctx, LGFX_Sprite& canvas) override;
  app::Nav handleEvent(const app::Event& msg, app::AppContext& ctx) override;

 private:
  Rect buttons_[3];
};

}  // namespace ui
}  // namespace reader

#endif  // EXPERIMENTAL_USERS_ZHENGSHUYU_READER_INCLUDE_UI_PAGES_LANGUAGE_PICKER_PAGE_H_
