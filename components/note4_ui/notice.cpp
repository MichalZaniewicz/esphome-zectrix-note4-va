#include "notice.h"

#include <algorithm>
#include <cstddef>
#include <cstring>

#include "notice_icons.h"
#include "ui_util.h"

#ifdef USE_ESP32
#include "esp_attr.h"
#endif

namespace esphome {
namespace note4_ui {

using namespace uu;

namespace {

const Color K = ink(0);
const Color WH = ink(255);

// ---- icons ----------------------------------------------------------------

const NoticeIconDef *find_icon(const std::string &name) {
  for (int i = 0; i < NOTICE_ICON_COUNT; i++)
    if (name == NOTICE_ICONS[i].name)
      return &NOTICE_ICONS[i];
  return &NOTICE_ICONS[0];  // bullhorn
}

// The icon at one of NOTICE_ICON_SIZES, centred on (cx, cy), in c.
void icon(Display &d, const std::string &name, int cx, int cy, int px, Color c) {
  int k = -1;
  for (int i = 0; i < (int) (sizeof(NOTICE_ICON_SIZES) / sizeof(NOTICE_ICON_SIZES[0])); i++)
    if (NOTICE_ICON_SIZES[i] == px)
      k = i;
  if (k < 0)
    return;
  const uint8_t *b = find_icon(name)->bits[k];
  const int stride = (px + 7) / 8, x0 = cx - px / 2, y0 = cy - px / 2;
  for (int y = 0; y < px; y++)
    for (int x = 0; x < px; x++)
      if (b[y * stride + x / 8] & (0x80 >> (x % 8)))
        d.draw_pixel_at(x0 + x, y0 + y, c);
}

// ---- text -----------------------------------------------------------------

struct Head {
  Font *f;
  int size, pitch;
  std::vector<std::string> lines;
};

// The headline in the largest size that fits: 40 px in two lines, 34 in two,
// 28 in three, 24 in four. With a body under it the 40 is skipped, so the
// two read as title and text.
Head headline(const PageFonts &f, const std::string &s, int w, int max_lines, bool body) {
  struct Step {
    Font *f;
    int size, pitch, lines;
  };
  const Step ladder[] = {{f.notice_xl, 40, 44, 2}, {f.notice_l, 34, 38, 2}, {f.notice_m, 28, 32, 3}, {f.title, 24, 28, 4}};
  for (int i = body ? 1 : 0; i < 4; i++) {
    const Step &st = ladder[i];
    if (st.f == nullptr)
      continue;
    auto L = wrap(st.f, s, w);
    if ((int) L.size() <= std::min(st.lines, max_lines))
      return {st.f, st.size, st.pitch, L};
  }
  auto L = wrap(f.title, s, w);
  if ((int) L.size() > max_lines) {
    L.resize(max_lines);
    L.back() = fit(f.title, L.back() + "…", w);
  }
  return {f.title, 24, 28, L};
}

std::vector<std::string> body_lines(const PageFonts &f, const std::string &s, int w, int max_lines) {
  auto L = wrap(f.body, s, w);
  if ((int) L.size() > max_lines) {
    L.resize(max_lines);
    L.back() = fit(f.body, L.back() + "…", w);
  }
  return L;
}

int block_height(const Head &h, int body_n) {
  return (int) h.lines.size() * h.pitch - (h.pitch - h.size) + (body_n > 0 ? 12 + 21 * body_n : 0);
}

std::string arrived(const Model &m) {
  return m.notice.hour >= 0 ? hhmm(m.notice.hour, m.notice.minute) : "";
}

// The clock in the corner (the screen's live region), or the hour it wakes at
// while the device sleeps for the night.
void corner(Display &d, const Model &m, const PageFonts &f, int y, Color fg, Color bg) {
  if (m.asleep_until >= 0) {
    text(d, f.label, 384, y - 4, fg, upper(m.tr->asleep_until) + " " + hhmm(m.asleep_until, 0), Align::RIGHT, bg, 1.2f);
    return;
  }
  text(d, f.time, 384, y, fg, hhmm(m.hour, m.minute), Align::RIGHT, bg);
}

void header(Display &d, const Model &m, const PageFonts &f, const std::string &label, Color fg, Color bg) {
  fill_circle(d, 19.5f, 18.5f, 3.5f, fg);
  text(d, f.label, 30, 23, fg, upper(label), Align::LEFT, bg, 1.5f);
  corner(d, m, f, 26, fg, bg);
  fill_rect(d, 16, 35, 369, 2, fg);
}

// "OK  GOT IT" at the right, baseline y: the key as a small box, as the setup draws it.
void ok_key(Display &d, const Model &m, const PageFonts &f, int right, int y, Color fg, Color bg) {
  const std::string word = upper(m.tr->notice_read);
  const int ww = measure(f.label, word, 1.2f);
  text(d, f.label, right, y, fg, word, Align::RIGHT, bg, 1.2f);
  const int kw = measure(f.label, "OK") + 10;
  const int kx = right - ww - 8 - kw;
  fill_round(d, kx, y - 12, kw, 16, 3, fg);
  text(d, f.label, kx + kw / 2, y - 1, bg, "OK", Align::CENTER, fg);
}

void signature(Display &d, const Model &m, const PageFonts &f, int x, int y, Color fg, Color bg) {
  std::string s;
  if (!m.notice.sender.empty())
    s = "\xe2\x80\x94 " + m.notice.sender + "  \xc2\xb7  ";
  s += arrived(m);
  text(d, f.small, x, y, fg, fit(f.small, s, 200), Align::LEFT, bg);
}

void footer(Display &d, const Model &m, const PageFonts &f) {
  dotted_hline(d, 16, 384, 258, K, 2, 2);
  signature(d, m, f, 16, 284, K, WH);
  ok_key(d, m, f, 384, 284, K, WH);
}

void warning_mark(Display &d, int x, int y, Color fg, Color bg) {
  // a filled triangle with a "!" cut out, 16 wide, apex at (x + 8, y)
  fill_poly(d, {{(float) x, (float) y + 16}, {(float) x + 8, (float) y}, {(float) x + 16, (float) y + 16}}, fg);
  fill_rect(d, x + 7, y + 5, 2, 6, bg);
  fill_rect(d, x + 7, y + 12, 2, 2, bg);
}

// ---- the four styles ------------------------------------------------------

void note(Display &d, const Model &m, const PageFonts &f) {
  const auto &n = m.notice;
  const Strings &T = *m.tr;
  header(d, m, f, T.notice_kind[0], K, WH);
  const bool titled = !n.title.empty();
  const Head h = headline(f, titled ? n.title : n.message, 262, titled ? 3 : 4, titled);
  const auto B = titled ? body_lines(f, n.message, 262, 3) : std::vector<std::string>{};
  const int total = block_height(h, B.size());
  const int top = std::max(50, 147 - total / 2);
  const int y = top + h.size * 78 / 100;
  for (size_t i = 0; i < h.lines.size(); i++)
    text(d, h.f, 120, y + i * h.pitch, K, h.lines[i]);
  const int yb = y + (h.lines.size() - 1) * h.pitch + 30;
  for (size_t i = 0; i < B.size(); i++)
    text(d, f.body, 120, yb + i * 21, K, B[i]);
  const int cy = std::max(104, std::min(150, top + total / 2));
  ring(d, 58, cy, 41, 2, K);
  icon(d, n.icon, 58, cy, 52, K);
  footer(d, m, f);
}

void important(Display &d, const Model &m, const PageFonts &f) {
  const auto &n = m.notice;
  const Strings &T = *m.tr;
  stroke_rect(d, 0, 0, W, H, K, 6);
  fill_rect(d, 0, 0, W, 45, K);
  warning_mark(d, 18, 14, WH, K);
  text(d, f.label, 42, 30, WH, upper(T.notice_kind[1]), Align::LEFT, K, 1.8f);
  corner(d, m, f, 32, WH, K);
  const bool titled = !n.title.empty();
  const Head h = headline(f, titled ? n.title : n.message, 256, 3, titled);
  const auto B = titled ? body_lines(f, n.message, 256, 4) : std::vector<std::string>{};
  const int total = block_height(h, B.size());
  const int top = std::max(58, 150 - total / 2);
  const int y = top + h.size * 78 / 100;
  for (size_t i = 0; i < h.lines.size(); i++)
    text(d, h.f, 122, y + i * h.pitch, K, h.lines[i]);
  const int yb = y + (h.lines.size() - 1) * h.pitch + 30;
  for (size_t i = 0; i < B.size(); i++)
    text(d, f.body, 122, yb + i * 21, K, B[i]);
  const int cy = std::max(100, std::min(150, top + total / 2));
  fill_circle(d, 62, cy, 42, K);
  icon(d, n.icon, 62, cy, 52, WH);
  fill_rect(d, 14, 254, 372, 2, K);
  signature(d, m, f, 22, 280, K, WH);
  ok_key(d, m, f, 378, 280, K, WH);
}

void urgent(Display &d, const Model &m, const PageFonts &f) {
  const auto &n = m.notice;
  const Strings &T = *m.tr;
  fill_rect(d, 0, 0, W, H, K);
  warning_mark(d, 15, 9, WH, K);
  text(d, f.label, 38, 23, WH, upper(T.notice_kind[2]), Align::LEFT, K, 1.8f);
  corner(d, m, f, 26, WH, K);
  fill_rect(d, 16, 35, 369, 2, WH);
  icon(d, n.icon, 200, 92, 80, WH);
  const bool titled = !n.title.empty();
  const Head h = headline(f, titled ? n.title : n.message, 360, 2, false);
  const int y = 158 + h.size * 78 / 100;
  for (size_t i = 0; i < h.lines.size(); i++)
    text(d, h.f, 200, y + i * h.pitch, WH, h.lines[i], Align::CENTER, K);
  if (titled) {
    const auto B = body_lines(f, n.message, 340, 2);
    const int yb = y + (h.lines.size() - 1) * h.pitch + 28;
    for (size_t i = 0; i < B.size(); i++)
      text(d, f.body, 200, yb + i * 21, WH, B[i], Align::CENTER, K);
  }
  // "OK  GOT IT", centred, the key in white
  const std::string word = upper(T.notice_read);
  const int ww = measure(f.label, word, 1.2f), kw = measure(f.label, "OK") + 10;
  const int x0 = 200 - (ww + kw + 8) / 2;
  fill_round(d, x0, 272, kw, 16, 3, WH);
  text(d, f.label, x0 + kw / 2, 283, K, "OK", Align::CENTER, WH);
  text(d, f.label, x0 + kw + 8, 284, WH, word, Align::LEFT, K, 1.2f);
}

void joy(Display &d, const Model &m, const PageFonts &f) {
  const auto &n = m.notice;
  const Strings &T = *m.tr;
  header(d, m, f, T.notice_kind[3], K, WH);
  const int cx = 200, cy = 92;
  fill_circle(d, cx, cy, 38, K);
  icon(d, n.icon, cx, cy, 48, WH);
  // Confetti, fixed so every good-news screen looks the same.
  struct Bit {
    int dx, dy;
    char k;  // o dot, r ring, / and \ dashes
  };
  static const Bit C[] = {{-112, -30, 'o'}, {-86, 18, '/'},  {-128, 26, 'r'}, {-70, -40, '\\'}, {-150, -8, '/'},
                          {112, -26, 'r'},  {88, 22, 'o'},   {134, 14, '\\'}, {74, -42, '/'},   {152, -18, 'o'},
                          {-98, 42, 'o'},   {104, 44, '/'},  {-56, 40, 'r'},  {58, 38, '\\'}};
  for (const auto &b : C) {
    const float x = cx + b.dx, y = cy + b.dy;
    if (b.k == 'o')
      fill_circle(d, x, y, 3, K);
    else if (b.k == 'r')
      ring(d, x, y, 3.5f, 2, K);
    else if (b.k == '/')
      thick_line(d, x - 5, y + 4, x + 5, y - 4, 3, K);
    else
      thick_line(d, x - 5, y - 4, x + 5, y + 4, 3, K);
  }
  const bool titled = !n.title.empty();
  const Head h = headline(f, titled ? n.title : n.message, 360, 2, titled);
  const int y = 150 + h.size * 78 / 100;
  for (size_t i = 0; i < h.lines.size(); i++)
    text(d, h.f, 200, y + i * h.pitch, K, h.lines[i], Align::CENTER);
  if (titled) {
    const auto B = body_lines(f, n.message, 340, 2);
    const int yb = y + (h.lines.size() - 1) * h.pitch + 26;
    for (size_t i = 0; i < B.size(); i++)
      text(d, f.body, 200, yb + i * 21, K, B[i], Align::CENTER);
  }
  footer(d, m, f);
}

}  // namespace

// ---------------------------------------------------------------------------
NoticeStyle notice_style(const std::string &raw) {
  const std::string s = lower(raw);
  if (s == "important" || s == "warning")
    return NoticeStyle::IMPORTANT;
  if (s == "urgent" || s == "alarm" || s == "critical")
    return NoticeStyle::URGENT;
  if (s == "joy" || s == "good" || s == "good_news" || s == "celebrate")
    return NoticeStyle::JOY;
  return NoticeStyle::NOTE;
}

const char *notice_style_name(NoticeStyle s) {
  switch (s) {
    case NoticeStyle::IMPORTANT:
      return "important";
    case NoticeStyle::URGENT:
      return "urgent";
    case NoticeStyle::JOY:
      return "joy";
    default:
      return "note";
  }
}

std::string notice_icon_name(const std::string &raw) {
  std::string s = lower(raw);
  if (s.rfind("mdi:", 0) == 0)
    s = s.substr(4);
  return find_icon(s)->name;
}

void notice_draw(Display &d, const Model &m, const PageFonts &f) {
  if (f.title == nullptr || f.body == nullptr || f.small == nullptr || f.label == nullptr || f.time == nullptr)
    return;
  switch (m.notice.style) {
    case NoticeStyle::IMPORTANT:
      important(d, m, f);
      break;
    case NoticeStyle::URGENT:
      urgent(d, m, f);
      break;
    case NoticeStyle::JOY:
      joy(d, m, f);
      break;
    default:
      note(d, m, f);
      break;
  }
}

std::vector<Rect> notice_live(const Model &m) {
  if (m.asleep_until >= 0)
    return {};
  // The clock in the header: on white, or on black (important, urgent).
  if (m.notice.style == NoticeStyle::IMPORTANT)
    return {{296, 10, 92, 28}};
  return {{296, 6, 92, 26}};
}

// ---- kept over the night's deep sleep ---------------------------------------
namespace {
struct Saved {
  uint32_t magic;
  uint8_t active, style;
  int8_t hour, minute;
  char title[96], message[320], icon[32], sender[40];
  uint32_t sum;
};
#ifdef USE_ESP32
RTC_DATA_ATTR Saved saved_notice;
#else
Saved saved_notice;
#endif
const uint32_t MAGIC = 0x4e4f5443;  // "NOTC"

uint32_t checksum(const Saved &s) {
  const uint8_t *p = reinterpret_cast<const uint8_t *>(&s);
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < offsetof(Saved, sum); i++)
    h = (h ^ p[i]) * 16777619u;
  return h;
}

void copy(char *dst, size_t n, const std::string &s) {
  std::strncpy(dst, s.c_str(), n - 1);
  dst[n - 1] = 0;
}
}  // namespace

void notice_save(const Model &m) {
  Saved s{};
  s.magic = MAGIC;
  s.active = m.notice.active;
  s.style = (uint8_t) m.notice.style;
  s.hour = m.notice.hour;
  s.minute = m.notice.minute;
  copy(s.title, sizeof(s.title), m.notice.title);
  copy(s.message, sizeof(s.message), m.notice.message);
  copy(s.icon, sizeof(s.icon), m.notice.icon);
  copy(s.sender, sizeof(s.sender), m.notice.sender);
  s.sum = checksum(s);
  saved_notice = s;
}

bool notice_restore(Model &m) {
  const Saved &s = saved_notice;
  if (s.magic != MAGIC || s.sum != checksum(s) || !s.active)
    return false;
  m.notice.active = true;
  m.notice.style = (NoticeStyle) std::min<uint8_t>(s.style, 3);
  m.notice.hour = s.hour;
  m.notice.minute = s.minute;
  m.notice.title = s.title;
  m.notice.message = s.message;
  m.notice.icon = notice_icon_name(s.icon);
  m.notice.sender = s.sender;
  return true;
}

}  // namespace note4_ui
}  // namespace esphome
