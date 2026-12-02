// Skin "swiss". Ported from note4-style.html (idleB, answerB, weatherB,
// timerB). LISTEN, THINK and ANSWER follow the same grid: the conversation
// steps in the status bar, a 3 px rule under the head, the one black block
// marks what is happening.
#include "skin_swiss.h"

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
// Secondary text on white, on the 16-grey pages only (the darkest grey that
// still reads as secondary). Labels of 9-11 px and everything on the 1-bit
// conversation and timer screens stay black.
const Color MUTED = grey(80);

const int ANS_X = 16, ANS_W = 368;

// The conversation steps in the status bar: small caps, baseline 15, marks
// centred on the caps.
const int STEP_Y = 15, STEP_CY = 11;
const float STEP_LS = 1.2f;

// "7:32": minutes without a leading zero.
std::string mss(int s) {
  s = std::max(0, s);
  char b[16];
  snprintf(b, sizeof(b), "%d:%02d", s / 60, s % 60);
  return b;
}

std::string total_label(int s) { return s % 60 == 0 ? std::to_string(s / 60) : mss(s); }

// Width of uu::steps_strip's line (text, marks and gaps), for the live rect.
int strip_width(Font *f, const Model &m) {
  return steps_strip_width(f, m, STEP_LS);
}

}  // namespace

// ---------------------------------------------------------------------------
void SwissSkin::status_(Display &d, const Model &m, const std::string &left, int steps) {
  const Strings &T = *m.tr;
  hline(d, 16, 384, 22, K, 2);
  if (steps >= 0) {
    // In a conversation the steps take the place of the connection and battery.
    steps_strip(d, f_.i9b, m, 384, STEP_Y, STEP_CY, steps > 0, K, paper(), STEP_LS);
    text(d, f_.i10b, 16, 15, K, upper(left), Align::LEFT, paper(), 1);
    return;
  }
  text(d, f_.i10b, 16, 15, K, fit(f_.i10b, upper(left), 230, 1), Align::LEFT, paper(), 1);
  const std::string without = upper(T.without);
  std::string right = m.wifi ? "WI-FI" : without + " WI-FI";
  if (!m.ha)
    right += " · " + without + " HA";
  right += "   ";
  if (m.charging)
    right += upper(T.charging_abbr) + ". ";
  right += m.battery >= 0 ? std::to_string(m.battery) + " %" : "– %";
  text(d, f_.i10b, 384, 15, K, right, Align::RIGHT, paper(), 1);
}

void SwissSkin::draw(Display &d, Screen s, const Model &m) {
  switch (s) {
    case Screen::IDLE:
      idle_(d, m);
      break;
    case Screen::LISTEN:
      listen_(d, m);
      break;
    case Screen::THINK:
      think_(d, m);
      break;
    case Screen::ANSWER:
      answer_(d, m);
      break;
    case Screen::WEATHER:
      weather_(d, m);
      break;
    case Screen::TIMER:
      timer_(d, m);
      break;
    default:
      break;
  }
}

std::vector<Rect> SwissSkin::live_regions(Screen s, const Model &m) const {
  switch (s) {
    case Screen::IDLE: {
      std::vector<Rect> r{{8, 30, 380, 106}};
      if (m.timer_active)
        r.push_back({262, 174, 124, 120});
      return r;
    }
    case Screen::LISTEN:  // the seconds inside the black block, the voice
      return {{292, 54, 90, 32}, {12, 104, 376, 108}};
    case Screen::THINK: {  // the steps in the status bar, the step in its block
      const int sw = strip_width(f_.i9b, m);
      return {{384 - sw - 4, 2, sw + 8, 18}, {12, 152, 376, 38}};
    }
    case Screen::ANSWER:
      return answer_rects(answer_type_(m), m, ANS_X, ANS_W);
    case Screen::TIMER:
      return {{12, 76, 376, 112}, {12, 194, 376, 30}};
    default:
      return {};
  }
}

// ---------------------------------------------------------------------------
// PAGE OF THE DAY. Three columns under the clock; every column starts on the
// same label and numeral baselines, the timer's black block included.
void SwissSkin::idle_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  status_(d, m, weekday_short(T, m.weekday) + " " + ddmm(m.date) + " · " + m.room);
  text(d, f_.clock, 10, 130, K, hhmm(m.hour, m.minute), Align::LEFT, paper(), -3);
  std::string date = cap_first(m.weekday) + ", " + m.date;
  text(d, f_.i15s, 16, 156, K, date);
  int room = 368 - measure(f_.i15s, date) - 16;
  std::string wx = deg(m.temp_now) + " · " + m.condition;
  if (measure(f_.i15s, wx) > room)
    wx = deg(m.temp_now) + " · " + first_clause(m.condition);
  text(d, f_.i15s, 384, 156, K, fit(f_.i15s, wx, room), Align::RIGHT);
  hline(d, 16, 384, 168, K);
  vline(d, 132, 176, 292, K);
  vline(d, 256, 176, 292, K);
  const int LAB = 191, NUM = 226;

  // next: a long title takes two lines before it is cut
  text(d, f_.i9b, 16, LAB, K, upper(T.next), Align::LEFT, paper(), 1.2f);
  if (!m.next_time.empty() || !m.next_title.empty()) {
    text(d, f_.next, 15, NUM, K, m.next_time, Align::LEFT, paper(), -1);
    int y = 245;
    for (const auto &l : wrap_lines(f_.i13s, m.next_title, 110, 2)) {
      text(d, f_.i13s, 16, y, K, l);
      y += 17;
    }
    text(d, f_.i12, 16, y, MUTED, fit(f_.i12, m.next_in, 110));
  } else {
    text(d, f_.next, 15, NUM, K, "–", Align::LEFT, paper(), -1);
    text(d, f_.i13s, 16, 245, K, fit(f_.i13s, T.free_day, 110));
    text(d, f_.i12, 16, 262, MUTED, fit(f_.i12, T.nothing_planned, 110));
  }

  // now
  if (m.now_level == NowLevel::BRIEF) {
    text(d, f_.i9b, 142, LAB, K, upper(brief_label(m)), Align::LEFT, paper(), 1.2f);
    auto lines = wrap_lines(f_.i13s, brief_text(m), 108, 5);
    for (size_t i = 0; i < lines.size(); i++)
      text(d, f_.i13s, 142, 211 + (int) i * 17, K, lines[i]);
  } else {
    const bool alarm = m.now_level == NowLevel::ALARM;
    const int x = alarm ? 144 : 142, tw = alarm ? 102 : 110;
    const Color fg = alarm ? WH : K, bg = alarm ? K : paper();
    if (alarm)
      fill_rect(d, 136, 176, 116, 116, K);
    text(d, f_.i9b, x, LAB, fg, upper(alarm ? T.alarm : T.now), Align::LEFT, bg, 1.2f);
    auto title = wrap_lines(f_.title, m.now_title, tw, 2);
    for (size_t i = 0; i < title.size(); i++)
      text(d, f_.title, x - 1, 222 + (int) i * 26, fg, title[i], Align::LEFT, bg, -0.5f);
    // Body and detail follow the title, so a one-line title leaves no gap.
    const int by = 222 + 26 * ((int) std::max<size_t>(1, title.size()) - 1) + 24;
    text(d, f_.i11b, x, by, fg, fit_phrase(f_.i11b, m.now_body, tw), Align::LEFT, bg);
    text(d, f_.i10s, x, by + 16, fg, fit(f_.i10s, m.now_detail, tw), Align::LEFT, bg);
  }

  // timer block, or tomorrow when no timer runs
  if (m.timer_active) {
    // Whole minutes: the page is refreshed once a minute for a running timer.
    fill_rect(d, 264, 176, 120, 116, K);
    text(d, f_.i9b, 274, LAB, WH, upper(T.timer), Align::LEFT, K, 1.2f);
    const std::string n = std::to_string(timer_minutes_left(m));
    text(d, f_.card, 273, NUM, WH, n, Align::LEFT, K, -1);
    text(d, f_.i13s, 273 + measure(f_.card, n, -1) + 5, NUM, WH, "min", Align::LEFT, K);
    text(d, f_.i13s, 274, 246, WH, fit(f_.i13s, m.timer_name, 100), Align::LEFT, K);
    const float fr =
        m.timer_total > 0 ? std::min(1.0f, timer_minutes_left(m) * 60.0f / (float) m.timer_total) : 0.0f;
    fill_rect(d, 274, 266, 100, 1, WH);
    fill_rect(d, 274, 264, (int) std::lround(100 * fr), 5, WH);
  } else {
    text(d, f_.i9b, 266, LAB, K, upper(T.tomorrow), Align::LEFT, paper(), 1.2f);
    text(d, f_.card, 265, NUM, K, deg(m.fc_hi) + " / " + deg(m.fc_lo), Align::LEFT, paper(), -1);
    int y = 245;
    for (const auto &l : wrap_phrase(f_.i13s, m.fc_summary, 116, 2)) {
      text(d, f_.i13s, 266, y, K, l);
      y += 17;
    }
    text(d, f_.i12, 266, y, MUTED, fit_phrase(f_.i12, m.fc_detail, 116));
  }
}

// ---------------------------------------------------------------------------
// The head THINK and ANSWER share, so the answer reads as written into the
// same page: the steps in the status bar, the question, the 3 px rule.
void SwissSkin::conv_head_(Display &d, const Model &m, bool live) {
  const Strings &T = *m.tr;
  status_(d, m, hhmm(m.hour, m.minute), live ? 1 : 0);
  text(d, f_.i9b, 16, 44, K, upper(T.question), Align::LEFT, paper(), 1.2f);
  const std::string q = m.question.empty() ? std::string("…") : m.question;
  text(d, f_.question, 16, 67, K, fit(f_.question, q, 368, -0.3f), Align::LEFT, paper(), -0.3f);
  hline(d, 16, 384, 80, K, 3);
}

// The answer's type follows its length: the largest size the whole answer
// fits at, chosen from the complete answer so it never changes while being
// typed. Each first cap top sits ~16 px under the rule; with key facts the
// last line stays above their rule (228).
AnswerType SwissSkin::answer_type_(const Model &m) const {
  const bool facts = !m.facts.empty();
  const AnswerType types[] = {
      {f_.say_xl, 46, 132, 50, 2},              // a word or two
      {f_.fact, 30, 120, 36, facts ? 3 : 5},    // a sentence
      {f_.say_m, 24, 116, 30, facts ? 4 : 6},   // a few sentences
      {f_.i19, 19, 111, 27, facts ? 5 : 7},     // a paragraph
      // A long reply steps down once more before anything is cut.
      {f_.i15s, 15, 109, 20, facts ? 6 : 9},
  };
  return pick_answer_type(m, types, 5, ANS_W);
}

void SwissSkin::answer_(Display &d, const Model &m) {
  conv_head_(d, m, false);
  draw_answer(d, answer_type_(m), m, ANS_X, ANS_W, K, paper());
  if (m.facts.empty())
    return;
  hline(d, 16, 384, 228, K);
  for (size_t i = 0; i < m.facts.size() && i < 3; i++) {
    const int x = 16 + (int) i * 124;
    if (i)
      vline(d, x - 10, 236, 292, K);
    text(d, f_.fact, x - 1, 266, K, fit(f_.fact, m.facts[i].first, 112, -1), Align::LEFT, paper(), -1);
    text(d, f_.i11s, x, 286, K, fit_phrase(f_.i11s, m.facts[i].second, 112));
  }
}

// ---------------------------------------------------------------------------
void SwissSkin::weather_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  status_(d, m, hhmm(m.hour, m.minute) + " · " + T.weather);
  std::string hi = deg(m.fc_hi);
  text(d, f_.fc_hi, 8, 118, K, hi, Align::LEFT, paper(), -4);
  const std::string lo_txt = deg(m.fc_lo);
  const int lo_x = 14 + measure(f_.fc_hi, hi, -4);
  text(d, f_.fc_lo, lo_x, 118, MUTED, lo_txt);
  // The summary and detail sit beside the low; a wide pair ("-12° -18°")
  // reaches past 236, and the column then starts 10 px after it.
  const int cx = std::max(236, lo_x + measure(f_.fc_lo, lo_txt) + 10), cw = 384 - cx;
  text(d, f_.h26, 236, 54, K, fit(f_.h26, T.tomorrow, 148, -0.5f), Align::LEFT, paper(), -0.5f);
  // "Monday, 30 November" rarely fits 148 px in Polish or German: the date
  // alone then, "Tomorrow" above already says which day.
  std::string when = cap_first(m.fc_day) + ", " + m.fc_date;
  if (measure(f_.i12s, when) > 148)
    when = m.fc_date;
  text(d, f_.i12s, 236, 72, MUTED, fit(f_.i12s, when, 148));
  // The summary takes two lines when it needs them, the detail fills the
  // rest. The wind has its own place in the row at the bottom.
  auto sum = wrap_lines(f_.i14b, m.fc_summary, cw, 2);
  int sy = sum.size() > 1 ? 92 : 100;
  for (const auto &l : sum) {
    text(d, f_.i14b, cx, sy, K, l);
    sy += 16;
  }
  text(d, f_.i12s, cx, sy + 2, MUTED, fit_phrase(f_.i12s, m.fc_detail, cw));
  hline(d, 16, 384, 134, K);

  // hourly bars: temperature up, rain down
  float lo, hi_v;
  fc_range(m, lo, hi_v);
  const float lo_ref = std::floor(lo) - 2, span = std::max(7.0f, hi_v - lo_ref + 1);
  const int base = 204, bw = 12;
  const float pitch = 368.0f / 18;
  const float mx = std::max(0.7f, fc_rain_max(m));
  const int peak = fc_peak_index(m) < 18 ? fc_peak_index(m) : 17;
  text(d, f_.i9b, 16, 150, K, "°C");
  text(d, f_.i9b, 16, 226, K, "mm");
  for (int i = 0; i < 18; i++) {
    const int h = 6 + i;
    const int x = (int) std::lround(16 + i * pitch + (pitch - bw) / 2);
    const float tv = fc_temp_at(m, (float) h);
    const int bh = std::max(1, (int) std::lround((tv - lo_ref) / span * 56));
    fill_rect(d, x, base - bh, bw, bh, K);
    float mm = m.fc_rain[i];
    if (!std::isnan(mm) && mm >= 0.05f)
      fill_rect(d, x, base + 4, bw, std::max(1, (int) std::lround(mm / mx * 30)), tone(120));
    if (h % 3 == 0)
      text(d, f_.i10b, x + bw / 2, 252, K, std::to_string(h), Align::CENTER);
    if (i == 0 || i == peak || i == 17)
      text(d, f_.i11b, x + bw / 2, base - bh - 5, K, deg(tv), Align::CENTER);
  }
  hline(d, 16, 384, base + 1, K);
  hline(d, 16, 384, 266, K);
  const std::pair<const char *, const std::string *> facts[3] = {
      {T.humidity, &m.fc_humidity}, {T.sunset, &m.fc_sunset}, {T.wind, &m.fc_wind}};
  for (int i = 0; i < 3; i++) {
    const int x = 16 + i * 124;
    const int lw = measure(f_.i11s, facts[i].first);
    text(d, f_.i11s, x, 287, MUTED, facts[i].first);
    text(d, f_.i12b, x + lw + 6, 287, K, fit(f_.i12b, *facts[i].second, 124 - lw - 14));
  }
}

// ---------------------------------------------------------------------------
// TIMER. 1-bit: everything black. The end time sits on the hints' baseline
// under a caps label, like the page of the day's columns.
void SwissSkin::timer_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  status_(d, m, hhmm(m.hour, m.minute) + " · " + T.timer);
  text(d, f_.h26, 16, 60, K, fit(f_.h26, m.timer_name, 260, -0.5f), Align::LEFT, paper(), -0.5f);
  text(d, f_.i13s, 384, 60, K, subst(T.of_total, mss(m.timer_total)), Align::RIGHT);
  fixed_digits(d, f_.clock, 200, 180, K, mss(m.timer_remaining));
  stroke_rect(d, 16, 198, 368, 14, K);
  fill_rect(d, 16, 198, (int) std::lround(368 * timer_frac(m)), 14, K);
  for (int i = 0; i <= 10; i++) {
    int x = (int) std::lround(16 + i * 36.8f) - (i == 10 ? 1 : 0);
    vline(d, x, 214, i % 5 == 0 ? 222 : 218, K);
  }
  text(d, f_.i10b, 16, 234, K, "0");
  text(d, f_.i10b, 200, 234, K, dur_label(m.timer_total / 2), Align::CENTER);
  text(d, f_.i10b, 384, 234, K, total_label(m.timer_total), Align::RIGHT);
  hline(d, 16, 384, 248, K);
  text(d, f_.i9b, 16, 262, K, upper(T.end), Align::LEFT, paper(), 1.2f);
  text(d, f_.end, 15, 288, K, m.timer_end, Align::LEFT, paper(), -0.5f);
  hint(d, f_.i12b, Sym::DOWN, cap_first(T.pause), 384, 288, Align::RIGHT);
  hint(d, f_.i12b, Sym::DOT, cap_first(T.stop), 300, 288, Align::RIGHT);
  hint(d, f_.i12b, Sym::UP, "+1 min", 232, 288, Align::RIGHT);
}

// ---------------------------------------------------------------------------
// LISTEN: the huge word, the elapsed time in the black block, the voice as
// black bars across the full width, then the idle screen's three columns.
void SwissSkin::listen_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  status_(d, m, hhmm(m.hour, m.minute), 1);
  text(d, f_.big, 14, 82, K, T.listening, Align::LEFT, paper(), -1.5f);
  // "0:04", not "00:04": the leading zero ran into the block's right edge.
  fill_rect(d, 288, 34, 96, 54, K);
  text(d, f_.i9b, 296, 50, WH, fit(f_.i9b, upper(T.recording), 80, 1.2f), Align::LEFT, K, 1.2f);
  text(d, f_.next, 295, 80, WH, mss(m.listen_seconds), Align::LEFT, K, -1);
  hline(d, 16, 384, 96, K, 3);
  for (size_t i = 0; i < m.mic_history.size(); i++) {
    float l = std::min(1.0f, std::max(0.0f, m.mic_history[i]));
    int h = std::max(2, (int) std::lround(2 + l * 96));
    fill_rect(d, 16 + (int) i * 4, (int) std::lround(158 - h / 2.0f), 2, h, K);
  }
  hline(d, 16, 384, 216, K);
  vline(d, 132, 224, 292, K);
  vline(d, 256, 224, 292, K);
  text(d, f_.i9b, 16, 238, K, fit(f_.i9b, upper(T.speak_naturally), 110, 1.2f), Align::LEFT, paper(), 1.2f);
  auto hint_lines = wrap_lines(f_.i13s, T.stop_when_quiet, 110, 2);
  for (size_t i = 0; i < hint_lines.size(); i++)
    text(d, f_.i13s, 16, 258 + (int) i * 17, K, hint_lines[i]);
  text(d, f_.i9b, 142, 238, K, fit(f_.i9b, upper(T.wake_word), 110, 1.2f), Align::LEFT, paper(), 1.2f);
  text(d, f_.h26, 141, 268, K, fit(f_.h26, m.wake_word, 110, -0.5f), Align::LEFT, paper(), -0.5f);
  text(d, f_.i9b, 266, 238, K, fit(f_.i9b, upper(T.buttons), 118, 1.2f), Align::LEFT, paper(), 1.2f);
  hint(d, f_.i12b, Sym::DOT, cap_first(T.finish), 266, 260, Align::LEFT);
  hint(d, f_.i12b, Sym::DOWN, cap_first(T.cancel), 266, 282, Align::LEFT);
}

// THINK: the answer's head, then the huge word where the answer will be
// written, and the step under way in words, in the screen's black block.
// The steps themselves are in the status bar.
void SwissSkin::think_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  conv_head_(d, m, true);
  text(d, f_.big, 14, 139, K, T.thinking, Align::LEFT, paper(), -1.5f);
  const int step = std::max(0, std::min(2, m.pipeline_step));
  const std::string s = fit(f_.i15s, std::string(T.steps[step]) + "…", 352);
  fill_rect(d, 16, 156, measure(f_.i15s, s) + 16, 30, K);
  text(d, f_.i15s, 24, 176, WH, s, Align::LEFT, K);
  hint(d, f_.i12b, Sym::DOWN, cap_first(T.cancel), 384, 290, Align::RIGHT);
}

}  // namespace note4_ui
}  // namespace esphome
