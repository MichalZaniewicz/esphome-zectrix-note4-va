#include "pages.h"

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
void home(Display &d, const Model &m, const PageFonts &f) {
  const Strings &T = *m.tr;
  header(d, f, T.home_title, hhmm(m.hour, m.minute));
  const size_t n = std::min<size_t>(m.home.size(), 8);
  const int rows = (int) ((n + 1) / 2);
  const int gap = 8, top = 52;
  const int cell_h = rows > 0 ? std::min(64, (292 - top - gap * (rows - 1)) / rows) : 64;
  for (size_t i = 0; i < n; i++) {
    const auto &r = m.home[i];
    const int x = 16 + (int) (i % 2) * 188, y = top + (int) (i / 2) * (cell_h + gap);
    const Color bg = r.alert ? K : CELL, fg = r.alert ? WH : K;
    fill_round(d, x, y, 180, cell_h, 10, bg);
    // Black on the grey cell: small grey text on grey all but vanished.
    text(d, f.small, x + 12, y + 19, r.alert ? WH : K, fit(f.small, r.label, 156), Align::LEFT, bg);
    // Long values ("open for 12 min") step down to the body size before cutting.
    Font *vf = measure(f.title, r.value) <= 156 ? f.title : f.body;
    text(d, vf, x + 12, y + cell_h - 12, fg, fit(vf, r.value, 156), Align::LEFT, bg);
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
