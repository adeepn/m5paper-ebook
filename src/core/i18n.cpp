#include "core/i18n.h"

namespace reader {
namespace core {
namespace {

Language g_language = Language::kEnglish;

// One row per Str id, in enum order: {English, Russian, Chinese}. English
// and Russian use ASCII punctuation plus — and … only (UI font coverage).
const char* const kStrings[static_cast<size_t>(Str::kCount)][3] = {
    // Common buttons and prompts.
    {"Back", "Назад", "返回"},
    {"Cancel", "Отмена", "取消"},
    {"OK", "ОК", "确定"},
    {"Delete", "Удалить", "删除"},
    {"On", "Вкл", "开"},
    {"Off", "Выкл", "关"},
    {"Loading...", "Загрузка...", "加载中..."},
    {"Cleaning...", "Очистка...", "清理中..."},
    {"Operation failed", "Ошибка операции", "操作失败"},
    {"Delete failed", "Ошибка удаления", "删除失败"},
    {"Cannot open book", "Книга не открывается", "无法打开该书籍"},
    {"No TF card detected", "Карта TF не найдена", "未检测到TF卡"},
    {"Insert a TF card and tap to retry", "Вставьте карту и коснитесь",
     "未检测到TF卡，插入后点击屏幕重试"},

    // Bookshelf.
    {"Books", "Полка", "书架"},
    {"Sort by", "Сортировка", "排序方式"},
    {"Recent", "Недавние", "最近阅读"},
    {"Title", "Название", "书名"},
    {"Progress", "Прогресс", "阅读进度"},
    {"Imported", "Новые", "最近导入"},
    {"Last read", "Последняя", "上次阅读"},
    {"Read (last)", "Прочитана (посл.)", "上次读完"},
    {"Finished", "Прочитана", "已读完"},
    {"Unread", "Не начата", "未读"},
    {"No books found.", "Книги не найдены.", "未找到书籍。"},
    {"Folder", "Папка", "文件夹"},
    {"Font missing, using built-in font", "Нет шрифта, включён встроенный",
     "字体文件缺失，正在使用内置字体"},
    {"Upload a font via \"Transfer\"", "Загрузите шрифт через Передачу",
     "请通过“传书”上传字体文件"},
    {"Delete book", "Удалить книгу", "删除书籍"},
    {"Delete \"{0}\"?", "Удалить \"{0}\"?", "确定删除《{0}》？"},
    {"Book and record are deleted.", "Книга и история удалятся.",
     "书籍文件和阅读记录都会删除，"},
    {"This cannot be undone.", "Действие необратимо.", "此操作不可恢复。"},
    {"Clear reading record", "Очистить историю", "清除阅读记录"},

    // Navigation shared by several pages.
    {"Previous", "Пред.", "上一页"},
    {"Next", "След.", "下一页"},
    {"Transfer", "Передача", "传书"},
    {"Settings", "Настройки", "设置"},
    {"Sleep", "Сон", "休眠"},
    {"Contents", "Оглавление", "目录"},
    {"Go to", "Перейти", "跳转"},

    // System settings.
    {"Settings", "Настройки", "系统设置"},
    {"Reading", "Чтение", "阅读设置"},
    {"UI font", "Шрифт UI", "界面字体"},
    {"Built-in", "Встроенный", "内置"},
    {"Sleep mode", "Режим сна", "休眠模式"},
    {"Light", "Лёгкий", "浅休眠"},
    {"Deep", "Глубокий", "深度休眠"},
    {"Lock screen", "Заставка", "锁屏壁纸"},
    {"Select", "Выбор", "选择"},
    {"None", "Нет", "未选择"},
    {"Old records", "Старые записи", "过期阅读记录"},
    {"Clean", "Чистка", "清理"},
    {"Font cache", "Кэш шрифта", "字体缓存"},
    {"Guide", "Справка", "使用说明"},
    {"Read", "Читать", "阅读"},
    {"Clear font cache", "Очистка кэша шрифта", "清理字体缓存"},
    {"No unused caches.", "Нет лишних кэшей.", "没有未使用的缓存。"},
    {"Caches in use are kept.", "Активные кэши останутся.",
     "正在使用的缓存会保留。"},
    {"Delete {0} unused caches,", "Удалить {0} лишних кэшей,",
     "删除 {0} 个未使用的缓存，"},
    {"Total {0}.", "Всего {0}.", "共 {0}。"},

    // Layout settings.
    {"Layout", "Вёрстка", "排版设置"},
    {"Controls", "Управление", "操作设置"},
    {"Body font", "Шрифт текста", "正文字体"},
    {"Font size", "Размер шрифта", "正文字号"},
    {"Fixed", "Фикс.", "固定"},
    {"Direction", "Направление", "阅读方向"},
    {"Spacing", "Интервал", "行间距"},
    {"Spacing 1.0-3.0", "Интервал 1.0-3.0", "行间距 1.0-3.0"},
    {"Margin", "Поля", "页边距"},
    {"Indent", "Отступ", "段首缩进"},
    {"Underline", "Подчерк.", "行下虚线"},
    {"Justify", "Выравн.", "两端对齐"},
    {"Hyphenate", "Перенос", "自动断词"},

    // Controls settings.
    {"Full refresh", "Обновление", "全刷间隔"},
    {"Auto turn seconds", "Автолистание, с", "自动翻页秒数"},
    {"{0} p.", "{0} стр.", "{0} 页"},
    {"{0}s", "{0} с", "{0}秒"},
    {"Auto turn", "Автолистание", "自动翻页"},
    {"Auto turn", "Авто", "自动翻页"},
    {"Tap zones", "Зоны нажатий", "点击区域"},
    {"Columns", "Колонки", "三栏"},
    {"Grid", "Сетка", "九宫格"},
    {"Swipes", "Свайпы", "滑动操作"},
    {"Wheel", "Ролик", "滚轮方向"},
    {"Normal", "Обычное", "正常"},
    {"Inverted", "Инверсия", "反转"},
    {"BT pager", "BT-пейджер", "蓝牙翻页器"},
    {"Not connected", "Не подключён", "未连接"},
    {"Bluetooth pager not supported yet", "BT-пейджер пока недоступен",
     "蓝牙翻页器暂未支持"},
    {"Tap a zone to change its action", "Коснитесь зоны, чтобы изменить",
     "点区域切换功能"},
    {"Reset", "Сброс", "恢复默认"},
    {"Menu", "Меню", "菜单"},
    {"Refresh", "Обновить", "全刷"},
    {"None", "Нет", "无"},
    {"Swipe left", "Свайп влево", "向左滑"},
    {"Swipe right", "Свайп вправо", "向右滑"},
    {"Swipe up", "Свайп вверх", "向上滑"},
    {"Swipe down", "Свайп вниз", "向下滑"},

    // Reader.
    {"Auto turn: on ({0}s)", "Автолистание: вкл ({0} с)", "自动翻页：开（{0}秒）"},
    {"Auto turn: off", "Автолистание: выкл", "自动翻页：关"},
    {"No chapters", "Нет оглавления", "暂无目录"},
    {"Page", "Страница", "按页码"},
    {"Percent", "Процент", "按百分比"},
    {"Guide - {0}/{1}", "Справка - {0}/{1}", "使用说明 · {0}/{1}"},

    // Image picker.
    {"Image decode failed", "Ошибка декодирования", "图片解析失败"},
    {"No image files", "Нет изображений", "无图片文件"},
    {"Current", "Текущая", "当前选择"},
    {"Set as lock screen", "Сделать заставкой", "设为锁屏"},

    // Book session.
    {"Opening {0}", "Открытие {0}", "正在打开 {0}"},
    {"Parsing {0}", "Разбор {0}", "正在解析 {0}"},
    {"Empty file or read error", "Файл пуст или не читается",
     "文件为空或读取失败"},
    {"It was the best of times, it was the worst of times, it was the age of "
     "wisdom, it was the age of foolishness, it was the epoch of belief, it "
     "was the epoch of incredulity.\n"
     "The year was one of those years when the world seemed to stand still, "
     "and every page turned opened a new story.",
     "Шёл тихий вечер, и над рекой поднимался туман. Ветер шелестел "
     "страницами старой книги, словно перечитывая её заново.\n"
     "Герой стоял на берегу и смотрел вдаль, думая о дороге домой, о "
     "прожитых годах и о том, что ещё впереди.",
     "滚滚长江东逝水，浪花淘尽英雄。是非成败转头空。青山依旧在，几度夕阳红。"
     "白发渔樵江渚上，惯看秋月春风。一壶浊酒喜相逢。古今多少事，都付笑谈中。\n"
     "话说天下大势，分久必合，合久必分。周末七国分争，并入于秦。及秦灭之后，"
     "楚、汉分争，又并入于汉。汉朝自高祖斩白蛇而起义，一统天下，后来光武中兴，"
     "传至献帝，遂分为三国。"},

    // Power service.
    {"System is sleeping", "Устройство спит", "系统已进入休眠"},
    {"Press or turn the wheel to wake", "Нажмите или поверните ролик",
     "按下或拨动滚轮即可唤醒"},
    {"Hold the wheel for 2 s to wake", "Удерживайте ролик 2 с",
     "向内长按滚轮键2秒即可唤醒"},

    // WiFi transfer.
    {"WiFi Transfer", "WiFi Передача", "WiFi 传书"},
    {"Wireless transfer guide", "Беспроводная передача книг",
     "【 无线传书指南 】"},
    {"Step 1: connect to the WiFi AP", "Шаг 1: подключитесь к WiFi",
     "第一步：连接 WiFi 热点"},
    {"      SSID: M5PaperAP", "      SSID: M5PaperAP", "      SSID：M5PaperAP"},
    {"      Password: 12345678", "      Пароль: 12345678",
     "      密码：12345678"},
    {"Step 2: open in a browser", "Шаг 2: откройте в браузере",
     "第二步：打开浏览器访问"},
    {"Step 3: upload files on the page", "Шаг 3: загрузите файлы",
     "第三步：在网页中上传文件"},
    {"Stop transfer", "Завершить", "结束传书"},

    // Full user guide text (paged by UserGuidePage).
    {R"====([FEATURES]

1. Bookshelf: lists the .txt and .epub books in /books on the SD card (TXT supports UTF-8, UTF-16 LE/BE, GBK/GB18030; EPUB shows the book title and standalone illustration pages) with reading progress. Tap the sort item in the header to sort by recent read, title, progress or recent import. Long-press a book to clear its record or delete the file. Swipe or turn the wheel to change pages, press the wheel for a full refresh. The bottom bar opens Transfer, Settings and Sleep.

2. Wireless transfer: starts a local WiFi hotspot. Connect a phone or computer and open the IP address shown on screen in a browser to upload and manage books (/books), fonts (/fonts, .ttf/.otf/.bin) and lock-screen images (/images, 540x960 .png/.jpg).

3. Reading settings (from system settings or the reader menu), two pages switched by the bottom-right button:
3.1 Layout: body font and size (scalable fonts 20-60px, tap the number to type), line spacing (1.0-3.0), margins (0-80px), paragraph indent, underline, justification, hyphenation, four reading directions, with a live preview.
3.2 Controls: full refresh interval (every N page turns), auto page turn (on/off and seconds), tap zones, swipe actions, wheel direction.
3.3 Tap zones: three columns or a 3x3 grid; tap a zone in the sketch to cycle its action (previous page, next page, menu, refresh, none).
3.4 Swipes: assign an action to each swipe direction.

4. System settings:
4.1 UI font: built-in 30px font or a TTF/OTF font from /fonts.
4.2 Sleep mode: deep or light sleep, see "Sleep and wake" below.
4.3 Lock screen: enable the sleep wallpaper and pick an image from /images.
4.4 Cleanup: remove stale reading records and caches (.cfg/.idx/.epc/.toc) of deleted books, or unused TTF font cache files.
4.5 Language: English, Russian or Chinese, applied at once and saved.

5. Sleep and wake: tap Sleep on the bookshelf, in system settings or in the reader menu; waking returns to the previous page or reading position.
5.1 Deep sleep (default): the device powers off completely. Hold the wheel button for 3 s to power on.
5.2 Light sleep: the device stays powered; press or turn the wheel to wake at once, but standby uses more power. After 24 hours of light sleep the device switches to deep sleep.

[READING PAGE]

1. Page turns: by default tap the left 1/3 of the screen for the previous page and the right 1/3 for the next page; swipe left for next, right for previous; or turn the wheel. All of this can be changed in Controls.

2. Reader menu and contents: tap the center 1/3 or swipe down to open the menu with page number and progress, return to the bookshelf, open the contents (chapter jump and page/percent jump), open reading settings or sleep. Tap the empty area above to close the menu.

3. Auto page turn: when enabled in Controls, the reader turns to the next page every N seconds and stops at the end of the book; any input restarts the timer.

4. Full refresh: press the wheel on the reading page, bookshelf or contents page to clear ghosting at once.

[TROUBLESHOOTING]

Device frozen: if the device does not respond (for example holding the wheel for 3 s does not power it on or wake it), press the Reset button on the back and try again.
)====",
     R"====([ВОЗМОЖНОСТИ]

1. Полка: список книг .txt и .epub из /books на SD-карте (TXT поддерживает UTF-8, UTF-16 LE/BE, GBK/GB18030; EPUB показывает название книги и отдельные страницы с иллюстрациями) с прогрессом чтения. Коснитесь пункта сортировки в шапке, чтобы сортировать по недавним, названию, прогрессу или дате импорта. Долгое нажатие на книгу очищает запись или удаляет файл. Листайте свайпом или роликом, короткое нажатие ролика обновляет экран. Внизу — Передача, Настройки и Сон.

2. Передача по WiFi: устройство создаёт точку доступа. Подключите телефон или компьютер и откройте в браузере IP-адрес с экрана, чтобы загружать книги (/books), шрифты (/fonts, .ttf/.otf/.bin) и изображения заставки (/images, 540x960 .png/.jpg).

3. Настройки чтения (из системных настроек или меню чтения), две страницы переключаются кнопкой внизу справа:
3.1 Вёрстка: шрифт и размер текста (20-60px для векторных шрифтов, ввод числом по касанию), межстрочный интервал (1.0-3.0), поля (0-80px), абзацный отступ, подчёркивание, выравнивание, переносы, четыре направления чтения, предпросмотр внизу.
3.2 Управление: интервал полного обновления (каждые N страниц), автолистание (вкл/выкл и секунды), зоны нажатий, свайпы, направление ролика.
3.3 Зоны нажатий: три колонки или сетка 3x3; коснитесь зоны на схеме, чтобы сменить действие (предыдущая страница, следующая, меню, обновление, нет).
3.4 Свайпы: своё действие для каждого направления.

4. Системные настройки:
4.1 Шрифт UI: встроенный 30px или TTF/OTF из /fonts.
4.2 Режим сна: глубокий или лёгкий, см. "Сон и пробуждение" ниже.
4.3 Заставка: включить обои сна и выбрать изображение из /images.
4.4 Очистка: удалить старые записи чтения и кэши (.cfg/.idx/.epc/.toc) удалённых книг или неиспользуемые кэши TTF-шрифтов.
4.5 Язык: English, Русский или 中文; применяется сразу и сохраняется.

5. Сон и пробуждение: коснитесь Сон на полке, в настройках или в меню чтения; после пробуждения откроется прежняя страница или место чтения.
5.1 Глубокий сон (по умолчанию): устройство полностью выключается. Для включения удерживайте ролик 3 с.
5.2 Лёгкий сон: питание сохраняется, нажатие или поворот ролика будит сразу, но расход заряда выше. Через 24 часа лёгкого сна устройство переходит в глубокий сон.

[СТРАНИЦА ЧТЕНИЯ]

1. Листание: по умолчанию касание левой 1/3 экрана — предыдущая страница, правой 1/3 — следующая; свайп влево — следующая, вправо — предыдущая; также работает ролик. Всё это настраивается в Управлении.

2. Меню чтения и оглавление: коснитесь центральной 1/3 или проведите вниз, чтобы открыть меню с номером страницы и прогрессом, вернуться на полку, открыть оглавление (переход по главам и по странице/проценту), настройки чтения или сон. Касание пустой области выше закрывает меню.

3. Автолистание: при включении в Управлении страницы листаются каждые N секунд, в конце книги автолистание останавливается; любое действие перезапускает таймер.

4. Полное обновление: нажмите ролик на странице чтения, полке или оглавлении, чтобы сразу убрать остаточные изображения.

[ПРОБЛЕМЫ]

Устройство зависло: если оно не реагирует (например, удержание ролика 3 с не включает и не будит его), нажмите кнопку Reset на задней панели и повторите попытку.
)====",
     R"====(【功能说明】

1. 书架：显示SD卡 /books 目录下的 .txt 与 .epub 书籍列表（TXT 支持 UTF-8、UTF-16 LE/BE、GBK/GB18030 编码，EPUB 优先展示书名并支持独立插图页）与阅读进度。点击顶栏中间排序项可按最近阅读、书名、阅读进度或最近导入排序；长按书籍可清除记录或删除文件。上下/左右滑动或拨动滚轮可翻页，短按滚轮键可全刷清残影，底部可进入传书、设置或休眠。

2. 无线传书：启动本地WiFi热点，手机或电脑连接热点后浏览器访问屏幕提示的IP地址，即可无线上传和管理书籍（/books）、字体（/fonts，支持 .ttf/.otf/.bin）及锁屏图片（/images，540x960 .png/.jpg）。

3. 阅读设置（系统设置与阅读菜单均可进入），分为两页，用底栏右侧按钮切换：
3.1 排版设置：正文字体与字号（矢量字体支持 20-60px，点击数字可直接输入）、行间距（1.0-3.0 倍）、页边距（0-80px）、段首缩进、行下虚线、两端对齐、自动断词、四个阅读方向（↓/←/↑/→），下方实时预览排版效果。
3.2 操作设置：全刷间隔（每翻 N 页全刷一次以清除残影）、自动翻页（开关与间隔秒数）、点击区域、滑动操作、滚轮方向。
3.3 点击区域：可选三栏或九宫格，点击示意图中的格子即可切换该区域的功能（上一页、下一页、菜单、全刷、无）。
3.4 滑动操作：可分别设置向左、右、上、下滑动时的功能。

4. 系统设置：
4.1 界面字体：支持内置 30px 字体或 /fonts 目录下的 TTF/OTF 字体。
4.2 休眠模式：深度休眠或浅休眠，区别见下方「休眠与唤醒」。
4.3 锁屏壁纸：可开启或关闭休眠壁纸，并在 /images 目录中选择图片。
4.4 缓存清理：一键清理已删除书籍遗留的无效阅读记录与缓存（.cfg/.idx/.epc/.toc），或清理当前未使用的 TTF 字体缓存文件。

5. 休眠与唤醒：在书架、系统设置或阅读菜单中点击「休眠」进入休眠，唤醒后回到休眠前的页面或阅读位置。
5.1 深度休眠（默认）：设备完全断电，最省电。向内长按滚轮键 3 秒开机。
5.2 浅休眠：设备保持供电，按下或上下拨动滚轮即可立即唤醒，但待机耗电更多；连续浅休眠超过 24 小时会自动转为深度休眠。

【阅读页操作】

1. 翻页：默认点击屏幕左侧 1/3 为上一页、右侧 1/3 为下一页，向左滑为下一页、向右滑为上一页；也可上下拨动滚轮翻页。以上都可以在「操作设置」中修改。

2. 阅读菜单与目录：默认点击屏幕中央 1/3 或向下滑唤出菜单，可查看页码与进度，或返回书架、打开目录（支持章节跳转与页码/百分比跳转）、打开阅读设置、进入休眠；点击上方空白处可关闭菜单。

3. 自动翻页：在「操作设置」中开启后，阅读页会按设定的秒数自动翻到下一页，翻到书末自动停止；任何操作都会重新开始计时。

4. 强制全刷：在阅读页、书架或章节目录页向内短按滚轮键，可立即执行一次全局刷新以清除屏幕残影。

【常见问题】

设备卡死：如果设备没有反应（例如长按滚轮键 3 秒仍无法开机或唤醒），请先按一下机器背面的 Reset 按键，然后再次尝试开机。
)===="},
};

}  // namespace

const char* Tr(Str id) {
  const size_t index = static_cast<size_t>(id);
  if (index >= static_cast<size_t>(Str::kCount)) return "";
  return kStrings[index][static_cast<size_t>(g_language)];
}

std::string TrFmt(Str id, std::initializer_list<std::string> args) {
  std::string out = Tr(id);
  size_t i = 0;
  for (const std::string& arg : args) {
    const std::string token = "{" + std::to_string(i++) + "}";
    size_t pos = 0;
    while ((pos = out.find(token, pos)) != std::string::npos) {
      out.replace(pos, token.size(), arg);
      pos += arg.size();
    }
  }
  return out;
}

void SetLanguage(Language language) {
  if (static_cast<int>(language) >= kLanguageCount) {
    language = Language::kEnglish;
  }
  g_language = language;
}

Language CurrentLanguage() { return g_language; }

const char* LanguageCode(Language language) {
  switch (language) {
    case Language::kRussian:
      return "ru";
    case Language::kChinese:
      return "zh";
    case Language::kEnglish:
      break;
  }
  return "en";
}

Language ParseLanguage(const std::string& code) {
  if (code == "ru") return Language::kRussian;
  if (code == "zh") return Language::kChinese;
  return Language::kEnglish;
}

const char* LanguageName(Language language) {
  switch (language) {
    case Language::kRussian:
      return "Русский";
    case Language::kChinese:
      return "中文";
    case Language::kEnglish:
      break;
  }
  return "English";
}

const char* LanguagePickerTitle() { return "Language / Язык / 语言"; }

}  // namespace core
}  // namespace reader
