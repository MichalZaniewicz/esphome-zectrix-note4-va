// Skin "paper". Ported from note4-style.html (idleA, answerA, weatherA,
// timerA) and note4-makiety.html (drawListen, drawTyping).
#include "skin_paper.h"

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

const int ANS_X = 16, ANS_W = 368;

// The question card THINK and ANSWER share; the answer is written under it.
const int Q_Y = 32, Q_H = 48;

// The conversation steps in the status bar: small caps, baseline 15, marks
// centred on the caps.
const int STEP_Y = 15, STEP_CY = 11;
const float STEP_LS = 1.3f;

// "7:32": minutes without a leading zero.
std::string mss(int s) {
  s = std::max(0, s);
  char b[16];
  snprintf(b, sizeof(b), "%d:%02d", s / 60, s % 60);
  return b;
}

// Width of uu::steps_strip's line (text, marks and gaps), for the live rect.
int strip_width(Font *f, const Model &m) {
  return steps_strip_width(f, m, STEP_LS);
}

}  // namespace

// ---------------------------------------------------------------------------
void PaperSkin::status_(Display &d, const Model &m, const std::string &left, bool inv, int steps) {
  const Color fg = inv ? WH : K, bg = inv ? K : paper();
  text(d, f_.l10b, 16, 15, fg, left, Align::LEFT, bg, 1.4f);
  hline(d, 0, W, 22, fg);
  if (steps >= 0) {
    // In a conversation the steps take the place of the status icons.
    steps_strip(d, f_.l9b, m, 384, STEP_Y, STEP_CY, steps > 0, fg, bg, STEP_LS);
    return;
  }
  // battery
  stroke_rect(d, 362, 6, 19, 10, fg);
  fill_rect(d, 381, 9, 2, 4, fg);
  if (m.battery >= 0) {
    int w = (int) std::lround(15 * std::min(100, m.battery) / 100.0f);
    fill_rect(d, 364, 8, w, 6, fg);
  }
  std::string pct = m.battery >= 0 ? std::to_string(m.battery) + "%" : "–";
  text(d, f_.l10b, 357, 15, fg, pct, Align::RIGHT, bg);
  if (m.charging)
    bolt(d, 357 - measure(f_.l10b, pct) - 9, 6, 9, fg);
  // wifi
  if (m.wifi) {
    for (float r : {3.5f, 7.0f, 10.5f})
      arc(d, 318, 16, r, 1.6f, -3.14159265f * 0.76f, -3.14159265f * 0.24f, fg);
  } else {
    thick_line(d, 310, 5, 326, 16, 1.6f, fg);
  }
  fill_circle(d, 318, 16, 1.4f, fg);
  // Home Assistant: house, door filled while connected
  polyline(d, {{294.5f, 11}, {300.5f, 5.5f}, {306.5f, 11}, {306.5f, 16.5f}, {294.5f, 16.5f}, {294.5f, 11}}, 1.3f, fg);
  if (m.ha)
    fill_rect(d, 299, 12, 2, 4, fg);
}

// ---------------------------------------------------------------------------
void PaperSkin::draw(Display &d, Screen s, const Model &m) {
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

std::vector<Rect> PaperSkin::live_regions(Screen s, const Model &m) const {
  switch (s) {
    case Screen::IDLE: {
      std::vector<Rect> r{{10, 36, 240, 72}};
      if (m.timer_active)
        r.push_back({264, 197, 121, 85});
      return r;
    }
    case Screen::LISTEN:
      return {{12, 124, 376, 90}, {328, 68, 60, 24}};
    case Screen::THINK: {  // the steps in the status bar, the step in words
      const int sw = strip_width(f_.l9b, m);
      return {{384 - sw - 4, 2, sw + 8, 19}, {12, 144, 376, 24}};
    }
    case Screen::ANSWER:
      return answer_rects(answer_type_(m), m, ANS_X, ANS_W);
    case Screen::TIMER:
      return {{102, 60, 196, 196}};
    default:
      return {};
  }
}

// ---------------------------------------------------------------------------
void PaperSkin::idle_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  status_(d, m, upper(m.room), false);
  text(d, f_.clock, 13, 102, K, hhmm(m.hour, m.minute));
  text(d, f_.date, 16, 129, K, fit(f_.date, m.weekday + ", " + m.date, 236));
  dotted_vline(d, 256, 32, 138, K);

  // weather now
  IconStyle st;
  if (m.condition_icon == "partlycloudy" || m.condition_icon.empty()) {
    sun(d, 352, 48, 13, 245, 150, true);
    cloud(d, 318, 72, 36, 252, 176, true);
  } else {
    weather_icon(d, m.condition_icon, 318, 66, 36, st);
  }
  text(d, f_.temp, 270, 124, K, deg(m.temp_now));
  if (!std::isnan(m.temp_hi) || !std::isnan(m.temp_lo)) {  // optional sensors: nothing to show without them
    sym(d, Sym::UP, 316, 111, 7, K);
    text(d, f_.l11b, 327, 113, K, deg(m.temp_hi));
    sym(d, Sym::DOWN, 316, 125, 7, K);
    text(d, f_.l11b, 327, 127, K, deg(m.temp_lo));
  }
  text(d, f_.l11, 270, 141, K, fit_phrase(f_.l11, m.condition, 384 - 270));

  // day timeline 06-22
  auto X = [](float h) { return (int) std::lround(16 + (h - 6) / 16 * 368); };
  const int ay = 176;
  const float nh = now_hours(m);
  fill_rect(d, 16, ay - 18, X(nh) - 16, 18, tone(214));
  for (const auto &e : m.events) {
    float a = std::max(6.0f, e.start_h), b = std::min(22.0f, e.end_h);
    if (b <= a)
      continue;
    int x0 = X(a), w = std::max(2, X(b) - x0);
    if (b - a > 1.0f) {  // long blocks lighter
      fill_rect(d, x0, ay - 15, w, 11, tone(120));
      stroke_rect(d, x0, ay - 15, w, 11, K);
    } else {
      fill_rect(d, x0, ay - 15, w, 11, K);
    }
  }
  hline(d, 16, 384, ay, K);
  for (int h = 6; h <= 22; h++) {
    bool big = h % 3 == 0;
    vline(d, X(h), ay, ay + (big ? 5 : 3), K);
    if (big)
      text(d, f_.l10b, X(h), ay + 15, K, std::to_string(h), Align::CENTER);
  }
  const int nx = X(nh);
  fill_poly(d, {{nx - 5.0f, ay - 24.0f}, {nx + 5.0f, ay - 24.0f}, {(float) nx, ay - 18.0f}}, K);
  vline(d, nx, ay - 20, ay, K);

  // cards: 8 px under the hour labels, 8 px over the footer line
  const int cy = 199, ch = 81, cw = 117, xs[3] = {16, 141, 266};
  next_card_(d, m, xs[0], cy, cw);
  now_card_(d, m, xs[1], cy, cw, ch);

  if (m.timer_active) {
    // Whole minutes: the page is refreshed once a minute for a running timer,
    // and the bar follows the minutes so it does not lag behind them.
    fill_round(d, xs[2], cy, cw, ch, 6, K);
    text(d, f_.l9b, xs[2] + 10, cy + 16, WH, upper(T.timer), Align::LEFT, K, 1.3f);
    const std::string n = std::to_string(timer_minutes_left(m));
    text(d, f_.card, xs[2] + 10, cy + 46, WH, n, Align::LEFT, K);
    text(d, f_.l13, xs[2] + 10 + measure(f_.card, n) + 5, cy + 46, WH, "min", Align::LEFT, K);
    text(d, f_.l13, xs[2] + 10, cy + 63, WH, fit(f_.l13, m.timer_name, cw - 20), Align::LEFT, K);
    const float fr =
        m.timer_total > 0 ? std::min(1.0f, timer_minutes_left(m) * 60.0f / (float) m.timer_total) : 0.0f;
    stroke_rect(d, xs[2] + 10, cy + 69, cw - 20, 6, WH);
    fill_rect(d, xs[2] + 11, cy + 70, (int) std::lround((cw - 22) * fr), 4, WH);
  } else {
    // No timer: tomorrow at a glance.
    stroke_round(d, xs[2], cy, cw, ch, 6, K);
    text(d, f_.l9b, xs[2] + 10, cy + 16, K, fit(f_.l9b, upper(T.tomorrow) + " · " + upper(weekday_short(T, m.fc_day)), cw - 12, 1.3f),
         Align::LEFT, paper(), 1.3f);
    text(d, f_.card, xs[2] + 10, cy + 46, K, deg(m.fc_hi) + " / " + deg(m.fc_lo));
    text(d, f_.l13, xs[2] + 10, cy + 63, K, fit_phrase(f_.l13, m.fc_summary, cw - 20));
    text(d, f_.l11i, xs[2] + 10, cy + 77, K, fit_phrase(f_.l11i, m.fc_detail, cw - 20));
  }

  text(d, f_.l10b, 200, 295, K, m.listening ? subst(T.say_wake, m.wake_word) : std::string(T.press_ok), Align::CENTER, paper(), 0.8f);
}

// "Next": the time, the title, how long until it. A title too long for one
// line takes two, and "in 1 h" moves up beside the time (or goes, when even
// that is too narrow), rather than cutting the title.
void PaperSkin::next_card_(Display &d, const Model &m, int x, int y, int w) {
  const Strings &T = *m.tr;
  const int tx = x + 10, tw = w - 20;
  stroke_round(d, x, y, w, 81, 6, K);
  text(d, f_.l9b, tx, y + 16, K, upper(T.next), Align::LEFT, paper(), 1.3f);
  if (m.next_title.empty() && m.next_time.empty()) {
    text(d, f_.next, tx, y + 43, K, "–");
    text(d, f_.l13, tx, y + 60, K, fit(f_.l13, T.nothing_more, tw));
    text(d, f_.l11i, tx, y + 74, K, fit(f_.l11i, T.in_calendar, tw));
    return;
  }
  text(d, f_.next, tx, y + 43, K, m.next_time);
  if (measure(f_.l13, m.next_title) <= tw) {
    text(d, f_.l13, tx, y + 60, K, m.next_title);
    text(d, f_.l11i, tx, y + 74, K, fit(f_.l11i, m.next_in, tw));
    return;
  }
  auto lines = wrap_lines(f_.l13, m.next_title, tw, 2);
  for (size_t i = 0; i < lines.size(); i++)
    text(d, f_.l13, tx, y + 60 + (int) i * 14, K, lines[i]);
  if (measure(f_.next, m.next_time) + 6 + measure(f_.l11i, m.next_in) <= tw)
    text(d, f_.l11i, x + w - 10, y + 43, K, m.next_in, Align::RIGHT);
}

// The "Now" card: BRIEF as the mockup (italic sentence), TODO as a framed
// card like "Next", ALARM in negative.
void PaperSkin::now_card_(Display &d, const Model &m, int x, int y, int w, int h) {
  const Strings &T = *m.tr;
  const int tx = x + 10, tw = w - 20;
  if (m.now_level == NowLevel::BRIEF) {
    stroke_round(d, x, y, w, h, 6, K);
    text(d, f_.l9b, tx, y + 16, K, fit(f_.l9b, upper(T.now) + " · " + upper(T.day), w - 14, 1.3f), Align::LEFT, paper(), 1.3f);
    auto lines = wrap_lines(f_.brief, brief_text(m), w - 18, 4);
    for (size_t i = 0; i < lines.size(); i++)
      text(d, f_.brief, tx, y + 33 + (int) i * 14, K, lines[i]);
    return;
  }
  const bool alarm = m.now_level == NowLevel::ALARM;
  const Color fg = alarm ? WH : K, bg = alarm ? K : paper();
  if (alarm)
    fill_round(d, x, y, w, h, 6, K);
  else
    stroke_round(d, x, y, w, h, 6, K);
  std::string label = upper(alarm ? T.alarm : T.now) + " · " + upper(now_kind(T, m.now_icon));
  text(d, f_.l9b, tx, y + 16, fg, fit(f_.l9b, label, w - 14, 1.3f), Align::LEFT, bg, 1.3f);
  auto title = wrap_lines(f_.title, m.now_title, tw, 2);
  if (title.size() <= 1) {
    if (!title.empty())
      text(d, f_.title, tx, y + 38, fg, title[0], Align::LEFT, bg);
    text(d, f_.l13, tx, y + 57, fg, fit_phrase(f_.l13, m.now_body, tw), Align::LEFT, bg);
    text(d, f_.l11i, tx, y + 73, fg, fit(f_.l11i, m.now_detail, tw), Align::LEFT, bg);
  } else {
    text(d, f_.title, tx, y + 36, fg, title[0], Align::LEFT, bg);
    text(d, f_.title, tx, y + 53, fg, title[1], Align::LEFT, bg);
    text(d, f_.l13, tx, y + 70, fg, fit_phrase(f_.l13, m.now_body, tw), Align::LEFT, bg);
  }
}

// ---------------------------------------------------------------------------
// The head THINK and ANSWER share: the steps in the status bar, the question
// in a framed card like the page of the day's, the answer written under it.
// Pure white: these screens refresh 1-bit, where a grey band dithers the
// italic into dots.
void PaperSkin::conv_head_(Display &d, const Model &m, bool live) {
  const Strings &T = *m.tr;
  status_(d, m, hhmm(m.hour, m.minute), false, live ? 1 : 0);
  stroke_round(d, 16, Q_Y, 368, Q_H, 6, K);
  text(d, f_.l9b, 26, Q_Y + 16, K, upper(T.question), Align::LEFT, paper(), 1.6f);
  const std::string q = m.question.empty() ? std::string("…") : m.question;
  text(d, f_.question, 26, Q_Y + 39, K, fit(f_.question, subst(T.quoted, q), 348));
}

// THINK. The steps are in the status bar; the page says what is happening,
// in words, where the answer will be written.
void PaperSkin::think_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  conv_head_(d, m, true);
  text(d, f_.big, 16, 131, K, T.thinking);
  const int step = std::max(0, std::min(2, m.pipeline_step));
  text(d, f_.date, 17, 161, K, std::string(T.steps[step]) + "…");
  hline(d, 16, 384, 264, K);
  keycap(d, f_.l12b, Sym::DOWN, T.cancel, 384, 289, Align::RIGHT);
}

// The answer's type follows its length: the largest size the whole answer
// fits at, chosen from the complete answer so it never changes while being
// typed. Each first cap top sits 16 px under the question card; the last
// line keeps clear of the footer rule (264).
AnswerType PaperSkin::answer_type_(const Model &m) const {
  const AnswerType types[] = {
      {f_.say_xl, 46, 128, 54, 2},  // a word or two
      {f_.say_l, 32, 119, 39, 4},   // a sentence
      {f_.answer, 22, 112, 28, 6},  // a few sentences
      // A long reply steps down once more before anything is cut.
      {f_.title, 16, 108, 20, 8},
  };
  return pick_answer_type(m, types, 4, ANS_W);
}

// ANSWER. The question card on top, the answer as large as it fits, the key
// facts in the footer.
void PaperSkin::answer_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  conv_head_(d, m, false);
  draw_answer(d, answer_type_(m), m, ANS_X, ANS_W, K, paper());

  hline(d, 16, 384, 264, K);
  const std::string details = cap_first(T.details);
  const int kw = 21 + measure(f_.l12b, details);
  std::string foot;
  for (const auto &fct : m.facts) {
    std::string item = fct.first + (fct.second.empty() ? "" : " " + fct.second);
    std::string trial = foot.empty() ? item : foot + " · " + item;
    if (measure(f_.l11, trial) > 368 - kw - 12)
      break;
    foot = trial;
  }
  if (foot.empty())
    foot = T.answer_from_ha;
  text(d, f_.l11, 16, 288, K, fit(f_.l11, foot, 368 - kw - 12));
  keycap(d, f_.l12b, Sym::DOWN, details, 384, 289, Align::RIGHT);
}

// ---------------------------------------------------------------------------
void PaperSkin::weather_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  status_(d, m, hhmm(m.hour, m.minute) + " · " + upper(T.weather), false);
  IconStyle st;
  st.cloud_top = 236;
  st.cloud_bottom = 120;
  // Sized to sit under the status bar and clear of the "Tomorrow" label: at
  // 46 the sun ran into both.
  const float s = 34, cx = 50, cy = 70;
  if (fc_has_rain(m)) {
    weather_icon(d, "rainy", cx, cy, s, st);
  } else {
    sun(d, cx + 0.944f * s, cy - 0.667f * s, 0.36f * s, 245, 150, true);
    cloud(d, cx, cy, s, 236, 120, true);
  }
  text(d, f_.l9b, 112, 40, K, fit(f_.l9b, upper(T.tomorrow) + " · " + upper(m.fc_day) + ", " + upper(m.fc_date), 272, 1.5f),
       Align::LEFT, paper(), 1.5f);
  std::string hi = deg(m.fc_hi);
  text(d, f_.fc_hi, 110, 90, K, hi);
  text(d, f_.fc_lo, 110 + measure(f_.fc_hi, hi) + 4, 90, K, "/ " + deg(m.fc_lo));
  // Mid-sentence, so the detail starts lower case ("Cloudy, rain from 17:00").
  // When the pair does not fit the line, the summary alone: the chart below
  // already marks where the rain starts.
  std::string sum = m.fc_summary.empty() ? m.fc_detail
                                         : m.fc_summary + (m.fc_detail.empty() ? "" : ", " + lower_first(m.fc_detail));
  if (!m.fc_summary.empty() && measure(f_.l13, sum) > 272)
    sum = m.fc_summary;
  text(d, f_.l13, 112, 110, K, fit(f_.l13, sum, 272));

  // temperature curve
  float lo, hi_v;
  fc_range(m, lo, hi_v);
  const float lo_ref = std::floor(lo) - 2, span = std::max(7.0f, hi_v - lo_ref + 1);
  const int base = 196;
  auto X = [](float h) { return 40 + (h - 6) / 18 * 344; };
  auto TY = [&](float v) { return base - (v - lo_ref) / span * 62; };
  std::vector<std::pair<float, float>> pts;
  for (float h = 6; h <= 24.001f; h += 0.25f)
    pts.emplace_back(X(h), TY(fc_temp_at(m, h)));
  std::vector<std::pair<float, float>> area;
  area.emplace_back(X(6), (float) base);
  area.insert(area.end(), pts.begin(), pts.end());
  area.emplace_back(X(24), (float) base);
  fill_poly(d, area, tone(206));
  polyline(d, pts, 2.2f, K);
  hline(d, 40, 384, base, K);
  text(d, f_.l9b, 16, 140, K, "°C");
  text(d, f_.l9b, 16, 222, K, "mm");
  const int peak = fc_peak_index(m);
  struct Mark {
    int i;
    Align a;
  };
  std::vector<Mark> marks{{0, Align::LEFT}};
  if (peak > 0 && peak < 18)
    marks.push_back({peak, Align::CENTER});
  marks.push_back({18, Align::RIGHT});
  for (auto &mk : marks) {
    float h = 6.0f + mk.i, v = fc_temp_at(m, h);
    fill_circle(d, X(h), TY(v), 3.5f, K);
    int dx = mk.a == Align::LEFT ? 6 : mk.a == Align::RIGHT ? -6 : 0;
    text(d, f_.l12b, (int) std::lround(X(h)) + dx, (int) std::lround(TY(v) - 8), K, deg(v), mk.a);
  }

  // rain bars
  const int pb = 238;
  const float mx = std::max(0.7f, fc_rain_max(m));
  for (int i = 0; i < 18; i++) {
    float mm = m.fc_rain[i];
    if (std::isnan(mm) || mm < 0.05f)
      continue;
    int bh = std::max(2, (int) std::lround(mm / mx * 26));
    int x = (int) std::lround(X(6.0f + i)) - 6;
    fill_rect(d, x, pb - bh, 12, bh, tone(92));
    stroke_rect(d, x, pb - bh, 12, bh, K);
  }
  hline(d, 40, 384, pb, K);
  if (!std::isnan(m.fc_rain_start_h)) {
    int rx = (int) std::lround(X(m.fc_rain_start_h)) - 9;
    dotted_vline(d, rx, 122, pb, K);
    // "RAIN 17:00": the hour axis below is in steps of three.
    char b[8];
    const int rh = (int) m.fc_rain_start_h, rm = (int) std::lround((m.fc_rain_start_h - rh) * 60);
    snprintf(b, sizeof(b), "%d:%02d", rh % 24, rm % 60);
    std::string rain = upper(T.rain) + " " + b;
    const int rw = measure(f_.l9b, rain, 1.2f);
    if (rx + 5 + rw > 384 && rx - 4 - rw < 40)  // fits neither side of the line
      rain = upper(T.rain);
    if (rx + 5 + measure(f_.l9b, rain, 1.2f) <= 384)
      text(d, f_.l9b, rx + 5, 130, K, rain, Align::LEFT, paper(), 1.2f);
    else
      text(d, f_.l9b, rx - 4, 130, K, rain, Align::RIGHT, paper(), 1.2f);
  }
  for (int h = 6; h <= 24; h += 3) {
    vline(d, (int) std::lround(X(h)), pb, pb + 4, K);
    text(d, f_.l10b, (int) std::lround(X(h)), pb + 15, K, std::to_string(h), Align::CENTER);
  }

  hline(d, 16, 384, 262, K);
  const std::pair<std::string, const std::string *> facts[3] = {
      {upper(T.wind), &m.fc_wind}, {upper(T.humidity), &m.fc_humidity}, {upper(T.sunset_long), &m.fc_sunset}};
  for (int i = 0; i < 3; i++) {
    int x = 16 + i * 124;
    if (i)
      vline(d, x - 10, 268, 296, K);
    text(d, f_.l9b, x, 277, K, fit(f_.l9b, facts[i].first, 112, 1.2f), Align::LEFT, paper(), 1.2f);
    text(d, f_.l14b, x, 294, K, fit(f_.l14b, *facts[i].second, 112));
  }
}

// ---------------------------------------------------------------------------
void PaperSkin::timer_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  status_(d, m, hhmm(m.hour, m.minute) + " · " + upper(T.timer), false);
  const float cx = 200, cy = 158, R = 92, th = 14;
  const float fr = timer_frac(m);
  ring(d, cx, cy, R - th / 2, th, tone(196));
  arc(d, cx, cy, R - th / 2, th, TOP, TOP + fr * 6.2831853f, K);
  ring(d, cx, cy, R, 1, K);
  ring(d, cx, cy, R - th, 1, K);
  for (int i = 0; i < 10; i++) {
    float a = TOP + i * 3.14159265f / 5;
    thick_line(d, cx + std::cos(a) * (R + 3), cy + std::sin(a) * (R + 3), cx + std::cos(a) * (R + 8),
               cy + std::sin(a) * (R + 8), 2, K);
  }
  text(d, f_.l10b, 200, (int) cy - 32, K, fit(f_.l10b, upper(m.timer_name), 140, 2), Align::CENTER, paper(), 2);
  fixed_digits(d, f_.timer, 200, (int) cy + 17, K, mss(m.timer_remaining));
  text(d, f_.l12, 200, (int) cy + 40, K, subst(T.of_total, mss(m.timer_total)), Align::CENTER);
  text(d, f_.l9b, 16, 128, K, "START", Align::LEFT, paper(), 1.4f);
  text(d, f_.times, 16, 150, K, m.timer_start);
  text(d, f_.l9b, 384, 128, K, upper(T.end), Align::RIGHT, paper(), 1.4f);
  text(d, f_.times, 384, 150, K, m.timer_end, Align::RIGHT);
  keycap(d, f_.l12b, Sym::UP, "+1 min", 16, 289, Align::LEFT);
  keycap(d, f_.l12b, Sym::DOT, T.stop, 200, 289, Align::CENTER);
  keycap(d, f_.l12b, Sym::DOWN, T.pause, 384, 289, Align::RIGHT);
}

// ---------------------------------------------------------------------------
// LISTEN: the one black screen (drawListen). The seconds share the big
// word's baseline, in the serif.
void PaperSkin::listen_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  fill_rect(d, 0, 0, W, H, K);
  status_(d, m, hhmm(m.hour, m.minute), true, 1);
  text(d, f_.big, 16, 88, WH, T.listening, Align::LEFT, K);
  // The dot stays put while the digits tick (it is outside the live rect).
  fill_circle(d, 384 - measure(f_.times, "0:00") - 12, 80, 4, WH);
  text(d, f_.times, 384, 88, WH, mss(m.listen_seconds), Align::RIGHT, K);
  for (size_t i = 0; i < m.mic_history.size(); i++) {
    float l = std::min(1.0f, std::max(0.0f, m.mic_history[i]));
    int h = std::max(2, (int) std::lround(2 + l * 78));
    fill_rect(d, 16 + (int) i * 4, (int) std::lround(168 - h / 2.0f), 2, h, WH);
  }
  text(d, f_.l13, 16, 248, WH, fit(f_.l13, std::string(T.speak_naturally) + ". " + T.stop_when_quiet, 368), Align::LEFT, K);
  keycap(d, f_.l12b, Sym::DOT, T.finish, 16, 289, Align::LEFT, WH, K);
  keycap(d, f_.l12b, Sym::DOWN, T.cancel, 384, 289, Align::RIGHT, WH, K);
}

}  // namespace note4_ui
}  // namespace esphome
