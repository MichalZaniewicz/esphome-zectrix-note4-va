#include "pages.h"
#include <cctype>

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "ui_util.h"

namespace esphome {
namespace note4_ui {

using namespace uu;

namespace {

const Color K = ink(0);
const Color WH = ink(255);
// Light greys: real greys on a 16-grey refresh; on a 1-bit one the driver
// turns them into white with an outline, never into a dot raster.
const Color CHIP = tone(222);
const Color CELL = tone(232);
// Secondary text; 110 read as faint on the panel at 13 px.
const Color MUTED = ink(80);
// Events already over: visibly behind, still readable (150 was barely there).
const Color PAST = ink(120);

std::string hm(float h) {
  if (std::isnan(h))
    return "";
  int mins = (int) std::lround(h * 60.0f);
  char b[8];
  snprintf(b, sizeof(b), "%d:%02d", (mins / 60) % 24, mins % 60);
  return b;
}

std::string duration(float h0, float h1) {
  const int mins = (int) std::lround((h1 - h0) * 60.0f);
  char b[16];
  if (mins <= 0)
    return "";
  if (mins < 60)
    snprintf(b, sizeof(b), "%d min", mins);
  else if (mins % 60 == 0)
    snprintf(b, sizeof(b), "%d h", mins / 60);
  else
    snprintf(b, sizeof(b), "%d:%02d h", mins / 60, mins % 60);
  return b;
}

// `right_short` stands in when `right` does not fit beside the title.
void header(Display &d, const PageFonts &f, const std::string &title, const std::string &right,
            const std::string &right_short = "") {
  text(d, f.title, 16, 30, K, fit(f.title, title, 230));
  const int room = 368 - measure(f.title, title) - 16;
  std::string r = right;
  if (measure(f.small, r) > room && !right_short.empty())
    r = right_short;
  text(d, f.small, 384, 29, MUTED, fit(f.small, r, room), Align::RIGHT);
  hline(d, 16, 384, 40, K, 2);
}

// ---------------------------------------------------------------------------
// AGENDA: all-day items as chips, then the timed events as rows. Past rows are
// grey, the running one has a black bar, a thin line marks "now".
void agenda(Display &d, const Model &m, const PageFonts &f) {
  const Strings &T = *m.tr;
  header(d, f, T.plan_title, cap_first(m.weekday) + ", " + m.date, m.date);
  int y = 52;

  // All-day items as light blocks, each wrapped to at most two lines (school
  // calendars write long titles); as many as leave room for three event rows.
  if (!m.allday.empty()) {
    const int line_h = 19;
    size_t shown = 0;
    for (const auto &item : m.allday) {
      // School calendars prefix a kind in brackets ("[kartkówka] Polish:
      // ..."): it becomes a small label over the title, not raw brackets.
      std::string tag, title = item;
      const size_t close = item.find(']');
      if (!item.empty() && item[0] == '[' && close != std::string::npos && close < 32) {
        tag = item.substr(1, close - 1);
        title = item.substr(close + 1);
        while (!title.empty() && title[0] == ' ')
          title.erase(0, 1);
      }
      const int tag_h = tag.empty() ? 0 : 13;
      auto lines = wrap_lines(f.body, title, 348, 2);
      const int h = tag_h + (int) lines.size() * line_h + 10;
      if (y + h > 292 - 3 * 30 && shown > 0)
        break;
      fill_round(d, 16, y, 368, h, 8, CHIP);
      if (!tag.empty())
        text(d, f.label, 26, y + 15, K, fit(f.label, upper(tag), 348, 1.2f), Align::LEFT, CHIP, 1.2f);
      for (size_t i = 0; i < lines.size(); i++)
        text(d, f.body, 26, y + tag_h + 19 + (int) i * line_h, K, lines[i], Align::LEFT, CHIP);
      y += h + 6;
      shown++;
    }
    if (shown < m.allday.size())
      text(d, f.small, 384, y + 8, MUTED, "+" + std::to_string(m.allday.size() - shown), Align::RIGHT);
    y += 6;
  }

  if (m.events.empty()) {
    const int cy = m.allday.empty() ? 160 : std::max(y + 40, 160);
    text(d, f.title, 200, cy, K, T.free_day, Align::CENTER);
    text(d, f.small, 200, cy + 24, MUTED, T.nothing_planned, Align::CENTER);
    return;
  }

  const float now = m.hour + m.minute / 60.0f;
  const int row_h = 30;
  const int max_rows = std::max(1, (292 - y) / row_h);
  // Start where it matters: drop finished events when they do not all fit.
  size_t first = 0;
  while (m.events.size() - first > (size_t) max_rows && first < m.events.size() && m.events[first].end_h <= now)
    first++;
  const size_t last = std::min(m.events.size(), first + max_rows);
  bool now_drawn = false;
  for (size_t i = first; i < last; i++) {
    const auto &e = m.events[i];
    const bool past = e.end_h <= now;
    const bool running = e.start_h <= now && now < e.end_h;
    const int ry = y + (int) (i - first) * row_h;
    if (!now_drawn && !past && !running && e.start_h > now) {
      // "now" sits between the last finished and the next event
      fill_circle(d, 18, ry - 3, 3, K);
      hline(d, 18, 384, ry - 3, K);
      now_drawn = true;
    }
    if (running)
      fill_rect(d, 16, ry + 2, 4, row_h - 6, K);
    const Color c = past ? PAST : K;
    text(d, f.time, 26, ry + 21, c, hm(e.start_h));
    text(d, f.body, 92, ry + 20, c, fit(f.body, e.title, 230));
    text(d, f.small, 384, ry + 20, past ? PAST : MUTED, duration(e.start_h, e.end_h), Align::RIGHT);
    if (i + 1 < last)
      dotted_hline(d, 92, 384, ry + row_h - 1, ink(180), 1, 3);
  }
  if (last < m.events.size())
    text(d, f.small, 384, 296, MUTED, "+" + std::to_string(m.events.size() - last), Align::RIGHT);
}

// ---------------------------------------------------------------------------
// HOME: up to eight cells, label over value; a cell in alert is inverted.
// The house page's pictograms: 24 x 24 at (x, y), 2 px strokes in c on bg.
static void home_icon(Display &d, const std::string &k, int x, int y, Color c, Color bg) {
  const float cx = x + 12, cy = y + 12;
  if (k == "temp") {
    // tube, a solid bulb, and the column rising out of it
    stroke_round(d, x + 8, y, 9, 18, 4, c, 2);
    fill_circle(d, cx + 0.5f, y + 18.5f, 5.5f, c);
    fill_rect(d, x + 11, y + 6, 3, 10, c);
    for (int i = 0; i < 3; i++)
      fill_rect(d, x + 18, y + 3 + i * 4, 3, 1, c);
  } else if (k == "humidity" || k == "leak") {
    thick_line(d, cx - 6, cy + 1.5f, cx, cy - 10, 2, c, true);
    thick_line(d, cx + 6, cy + 1.5f, cx, cy - 10, 2, c, true);
    ring(d, cx, cy + 4, 6.5f, 2, c);
    if (k == "leak")
      for (int i = 0; i < 2; i++)
        thick_line(d, x + 2 + i * 12, y + 23, x + 10 + i * 12, y + 23, 2, c);
  } else if (k == "window" || k == "window_open") {
    stroke_round(d, x + 2, y + 2, 20, 20, 2, c, 2);
    if (k == "window") {
      fill_rect(d, x + 11, y + 3, 2, 18, c);
      fill_rect(d, x + 3, y + 11, 18, 2, c);
    } else {
      // the right sash swung in: a narrower frame inside
      fill_rect(d, x + 11, y + 3, 2, 18, c);
      thick_line(d, x + 12, y + 3, x + 19, y + 6, 2, c);
      thick_line(d, x + 12, y + 21, x + 19, y + 18, 2, c);
      thick_line(d, x + 19, y + 6, x + 19, y + 18, 2, c);
    }
  } else if (k == "door" || k == "door_open") {
    stroke_round(d, x + 5, y + 1, 14, 22, 2, c, 2);
    if (k == "door") {
      fill_circle(d, x + 15, y + 12, 1.6f, c);
    } else {
      fill_rect(d, x + 7, y + 3, 10, 18, bg);
      thick_line(d, x + 7, y + 3, x + 15, y + 6, 2, c);
      thick_line(d, x + 15, y + 6, x + 15, y + 22, 2, c);
    }
  } else if (k == "vacuum") {
    ring(d, cx, cy, 10, 2, c);
    ring(d, cx, cy, 4, 2, c);
    thick_line(d, cx - 6, cy - 6, cx - 3, cy - 3, 2, c, true);
  } else if (k == "power") {
    const float p[][2] = {{14, 1}, {6, 13}, {12, 13}, {9, 23}, {18, 10}, {12, 10}, {14, 1}};
    for (int i = 0; i < 6; i++)
      thick_line(d, x + p[i][0], y + p[i][1], x + p[i + 1][0], y + p[i + 1][1], 2, c, true);
  } else if (k == "smoke") {
    thick_line(d, cx, y + 2, x + 2, y + 21, 2, c, true);
    thick_line(d, cx, y + 2, x + 22, y + 21, 2, c, true);
    thick_line(d, x + 2, y + 21, x + 22, y + 21, 2, c, true);
    fill_rect(d, x + 11, y + 8, 2, 7, c);
    fill_rect(d, x + 11, y + 17, 2, 2, c);
  } else if (k == "light") {
    ring(d, cx, cy - 3, 7, 2, c);
    fill_rect(d, x + 9, y + 15, 7, 2, c);
    fill_rect(d, x + 9, y + 19, 7, 2, c);
  } else if (k == "lock") {
    stroke_round(d, x + 4, y + 10, 16, 13, 2, c, 2);
    thick_line(d, x + 8, y + 10, x + 8, y + 6, 2, c);
    thick_line(d, x + 16, y + 10, x + 16, y + 6, 2, c);
    ring(d, cx, y + 6, 4, 2, c);
    fill_rect(d, x + 7, y + 6, 11, 4, bg);
    thick_line(d, x + 8, y + 9, x + 8, y + 6, 2, c);
    thick_line(d, x + 16, y + 9, x + 16, y + 6, 2, c);
  } else if (k == "plant") {
    thick_line(d, cx, y + 23, cx, y + 9, 2, c);
    ring(d, cx - 5, y + 9, 5, 2, c);
    ring(d, cx + 5, y + 13, 5, 2, c);
  }
}

// "21,5°" -> {"21", ",5°"}; "84%" -> {"84", "%"}; anything else -> {"", value}.
static void split_number(const std::string &v, std::string &num, std::string &rest) {
  size_t i = 0;
  if (i < v.size() && (v[i] == '-' || v[i] == '+'))
    i++;
  const size_t d0 = i;
  while (i < v.size() && std::isdigit((unsigned char) v[i]))
    i++;
  if (i == d0) {
    num.clear();
    rest = v;
    return;
  }
  num = v.substr(0, i);
  rest = v.substr(i);
}

// ---------------------------------------------------------------------------
// HOME: up to eight cells in two columns on hairlines, each with its pictogram,
// a caps label and the value; numbers set large with the decimals and unit
// smaller. A cell that needs attention is inverted, and the header says what.
void home(Display &d, const Model &m, const PageFonts &f) {
  const Strings &T = *m.tr;
  const size_t n = std::min<size_t>(m.home.size(), 8);
  std::string status = T.home_ok;
  int alerts = 0;
  for (size_t i = 0; i < n; i++)
    if (m.home[i].alert && alerts++ == 0)
      status = std::string(T.attention) + " " + m.home[i].label;
  if (alerts > 1)
    status += " +" + std::to_string(alerts - 1);
  header(d, f, T.home_title, status + "  ·  " + hhmm(m.hour, m.minute), hhmm(m.hour, m.minute));

  const int rows = (int) ((n + 1) / 2);
  const int top = 48;
  const int cell_h = rows > 0 ? std::min(62, (296 - top) / rows) : 62;
  const Color HAIR = ink(170);
  vline(d, 200, top + 6, top + rows * cell_h - 6, HAIR);
  for (int r = 1; r < rows; r++)
    hline(d, 16, 384, top + r * cell_h, HAIR);

  for (size_t i = 0; i < n; i++) {
    const auto &row = m.home[i];
    const int x = i % 2 == 0 ? 16 : 208, w = 176;
    const int y = top + (int) (i / 2) * cell_h;
    Color fg = K, bg = paper(), lab = MUTED;
    if (row.alert) {
      fill_round(d, x - 6, y + 4, w + 8, cell_h - 8, 8, K);
      fg = WH, bg = K, lab = WH;
    }
    std::string icon = row.icon;
    if (icon.empty() && !row.value.empty()) {
      if (row.value.find("°") != std::string::npos)
        icon = "temp";
      else if (row.value.back() == '%')
        icon = "humidity";
    }
    int tx = x;
    if (!icon.empty()) {
      home_icon(d, icon, x, y + (cell_h - 24) / 2, fg, bg);
      tx = x + 36;
    }
    const int room = x + w - tx;
    const int lab_y = y + cell_h / 2 - 7, val_y = y + cell_h / 2 + 21;
    text(d, f.label, tx, lab_y, lab, fit(f.label, upper(row.label), room, 1.2f), Align::LEFT, bg, 1.2f);

    std::string num, rest;
    split_number(row.value, num, rest);
    if (!num.empty() && f.value != nullptr && measure(f.value, num) + measure(f.title, rest) <= room) {
      // Large whole part, the decimals and unit in the title size.
      text(d, f.value, tx, val_y, fg, num, Align::LEFT, bg);
      text(d, f.title, tx + measure(f.value, num) + 1, val_y, fg, rest, Align::LEFT, bg);
    } else {
      // Long values ("open 12 min") step down to the body size before cutting.
      Font *vf = measure(f.title, row.value) <= room ? f.title : f.body;
      text(d, vf, tx, val_y - 2, fg, fit(vf, row.value, room), Align::LEFT, bg);
    }
  }
}

// ---------------------------------------------------------------------------
// NIGHT: a big quiet clock on paper, and what tomorrow starts with.
void night(Display &d, const Model &m, const PageFonts &f) {
  const Strings &T = *m.tr;
  text(d, f.small, 200, 46, MUTED, cap_first(m.weekday) + ", " + m.date, Align::CENTER);
  fixed_digits(d, f.clock, 200, 160, K, hhmm(m.hour, m.minute));
  hline(d, 150, 250, 190, ink(160));
  // The evening brief (HA writes it about tomorrow) or the forecast.
  std::vector<std::string> lines;
  bool label = true;
  if (!m.now_body.empty() && m.now_level == NowLevel::BRIEF) {
    lines = wrap_phrase(f.body, m.now_body, 340, 2);
    // "Tomorrow, frost in the morning..." already says it: no label over it.
    label = lower(m.now_body).rfind(lower(T.tomorrow), 0) != 0;
  }
  if (label)
    text(d, f.label, 200, 214, MUTED, upper(T.tomorrow), Align::CENTER, paper(), 1.5f);
  if (lines.empty() && !std::isnan(m.fc_hi))
    lines = {deg(m.fc_hi) + " / " + deg(m.fc_lo) + (m.fc_summary.empty() ? "" : "  ·  " + fit_phrase(f.body, m.fc_summary, 220))};
  for (size_t i = 0; i < lines.size(); i++)
    text(d, f.body, 200, 240 + (int) i * 22, K, lines[i], Align::CENTER);
}

}  // namespace

bool page_screen(Screen s) { return s == Screen::AGENDA || s == Screen::HOME || s == Screen::NIGHT; }

void pages_draw(Display &d, Screen s, const Model &m, const PageFonts &f) {
  if (f.title == nullptr || f.body == nullptr || f.small == nullptr || f.label == nullptr || f.time == nullptr ||
      f.clock == nullptr)
    return;
  switch (s) {
    case Screen::AGENDA:
      agenda(d, m, f);
      break;
    case Screen::HOME:
      home(d, m, f);
      break;
    case Screen::NIGHT:
      night(d, m, f);
      break;
    default:
      break;
  }
}

std::vector<Rect> pages_live(Screen s, const Model &m) {
  if (s == Screen::NIGHT)
    return {{16, 64, 368, 112}};
  return {};
}

}  // namespace note4_ui
}  // namespace esphome
