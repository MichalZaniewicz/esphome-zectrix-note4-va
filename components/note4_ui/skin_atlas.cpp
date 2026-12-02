// Skin "atlas" - see skin_atlas.h for the rules it is built on.
#include "skin_atlas.h"

#include <algorithm>
#include <cmath>

#include "ui_util.h"

namespace esphome {
namespace note4_ui {

using namespace uu;

namespace {

const Color K = ink(0);
const Color WH = ink(255);
// Secondary text: dark grey on 16 greys, black on 1-bit. 110 read as faint on
// the panel for 10-13 px text (the date line, the now band's detail).
const Color MUTED = ink(80);
const Color RULE = ink(150);   // hairlines: grey on 16 greys, still black on 1-bit
// Fills, light to dark. Light ones turn white + outline on a 1-bit refresh.
const Color BAND = tone(232);
const Color BAND_TODO = tone(222);
const Color TRACK = tone(214);
const Color AREA = tone(206);
const Color DONE = tone(160);
const Color EVENT = tone(70);

const int ANS_X = 16, ANS_W = 368;

IconStyle grey_icon() {
  IconStyle st;
  st.outline = false;
  st.cloud_top = 214;
  st.cloud_bottom = 150;
  st.sun_inner = 200;
  st.sun_outer = 140;
  st.sun_rays = false;
  st.line = ink(0);
  st.line_w = 2.5f;
  st.round = true;
  return st;
}

float day_x(float h) { return 16.0f + (std::min(22.0f, std::max(6.0f, h)) - 6.0f) / 16.0f * 368.0f; }

}  // namespace

// ---------------------------------------------------------------------------
void AtlasSkin::draw(Display &d, Screen s, const Model &m) {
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

std::vector<Rect> AtlasSkin::live_regions(Screen s, const Model &m) const {
  switch (s) {
    case Screen::IDLE: {
      std::vector<Rect> r{{8, 30, 244, 92}};
      if (m.timer_active)
        r.push_back({236, 262, 152, 32});
      return r;
    }
    case Screen::LISTEN:
      return {{12, 92, 376, 120}, {296, 36, 92, 38}};
    case Screen::THINK:  // the steps in the top bar, the step in words
      return {{150, 4, 242, 22}, {8, 162, 384, 26}};
    case Screen::ANSWER: {
      return answer_rects(answer_type_(m), m, ANS_X, ANS_W);
    }
    case Screen::TIMER:
      return {{60, 92, 280, 80}, {34, 180, 332, 26}};
    default:
      return {};
  }
}

// A quiet top line: caps label left, room and battery right.
void AtlasSkin::top_(Display &d, const Model &m, const std::string &left) {
  const Strings &T = *m.tr;
  std::string right = upper(m.room);
  if (!m.wifi)
    right = upper(T.without) + " WI-FI";
  else if (!m.ha)
    right = upper(T.without) + " HA";
  if (m.battery >= 0)
    right += " · " + std::to_string(m.battery) + "%" + (m.charging ? "+" : "");
  const int rw = measure(f_.label, right, 1.2f);
  text(d, f_.label, 16, 18, MUTED, fit(f_.label, upper(left), 368 - rw - 16, 1.2f), Align::LEFT, paper(), 1.2f);
  text(d, f_.label, 384, 18, MUTED, right, Align::RIGHT, paper(), 1.2f);
}

// ---------------------------------------------------------------------------
// PAGE OF THE DAY. 16 greys; the clock (and a timer) tick on white on top.
void AtlasSkin::idle_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  top_(d, m, m.weekday + " · " + m.date);

  // The clock, big and calm.
  text(d, f_.clock, 10, 112, K, hhmm(m.hour, m.minute), Align::LEFT, paper(), -3);

  // Weather now, right of the clock.
  if (!m.condition_icon.empty() || !std::isnan(m.temp_now)) {
    weather_icon(d, m.condition_icon.empty() ? "cloudy" : m.condition_icon, 290, 62, 21, grey_icon());
    text(d, f_.temp, 386, 104, K, deg(m.temp_now), Align::RIGHT);
    text(d, f_.small, 386, 122, MUTED, fit_phrase(f_.small, m.condition, 132), Align::RIGHT);
  }

  this->now_band_(d, m, 134);
  this->day_track_(d, m, 206);

  // Bottom row: what comes next, and tomorrow (or a running timer).
  const int y0 = 250;
  std::string lab = upper(T.next);
  if (!m.next_in.empty())
    lab += " · " + upper(m.next_in);
  text(d, f_.label, 16, y0 + 8, MUTED, fit(f_.label, lab, 200, 1.2f), Align::LEFT, paper(), 1.2f);
  if (!m.next_time.empty()) {
    text(d, f_.num, 15, y0 + 40, K, m.next_time, Align::LEFT, paper(), -0.5f);
    const int x = 16 + measure(f_.num, m.next_time, -0.5f) + 10;
    // A long title steps down to the small size before it is cut.
    Font *nf = measure(f_.body, m.next_title) <= 222 - x ? f_.body : f_.small;
    text(d, nf, x, y0 + 38, K, fit(nf, m.next_title, 222 - x));
  } else {
    text(d, f_.body, 16, y0 + 38, MUTED, cap_first(T.nothing_more_today));
  }
  vline(d, 228, y0, y0 + 44, RULE);
  if (m.timer_active) {
    text(d, f_.label, 240, y0 + 8, MUTED, fit(f_.label, upper(T.timer) + " · " + upper(m.timer_name), 144, 1.2f),
         Align::LEFT, paper(), 1.2f);
    text(d, f_.num, 240, y0 + 40, K, timer_minutes(m), Align::LEFT, paper(), -0.5f);
  } else {
    // "TOMORROW · RAIN FROM 17:00" when it fits, else "TOMORROW" alone: the
    // summary cut to "RAIN FRO..." said less than nothing.
    std::string tl = upper(T.tomorrow);
    if (!m.fc_summary.empty()) {
      const std::string with = tl + " · " + upper(fit_phrase(f_.label, m.fc_summary, 100));
      if (measure(f_.label, with, 1.2f) <= 144)
        tl = with;
    }
    text(d, f_.label, 240, y0 + 8, MUTED, tl, Align::LEFT, paper(), 1.2f);
    if (!std::isnan(m.fc_hi))
      text(d, f_.num, 240, y0 + 40, K, deg(m.fc_hi) + " / " + deg(m.fc_lo), Align::LEFT, paper(), -0.5f);
  }
}

// The one thing that matters now, as a band across the page: a light band
// for the day brief, a darker one for something to do, black for an alarm.
void AtlasSkin::now_band_(Display &d, const Model &m, int y) {
  const Strings &T = *m.tr;
  const int h = 60;
  const bool alarm = m.now_level == NowLevel::ALARM;
  const bool brief = m.now_level == NowLevel::BRIEF;
  const Color bg = alarm ? K : (brief ? BAND : BAND_TODO);
  const Color fg = alarm ? WH : K;
  fill_round(d, 12, y, 376, h, 12, bg);
  std::string label = alarm ? upper(T.alarm) : brief ? upper(brief_label(m)) : upper(T.now) + " · " + upper(now_kind(T, m.now_icon));
  text(d, f_.label, 26, y + 18, alarm ? WH : MUTED, fit(f_.label, label, 348, 1.2f), Align::LEFT, bg, 1.2f);
  if (brief) {
    auto lines = wrap_phrase(f_.body, brief_text(m), 348, 2);
    const int y1 = lines.size() > 1 ? y + 37 : y + 44;
    for (size_t i = 0; i < lines.size(); i++)
      text(d, f_.body, 26, y1 + (int) i * 17, fg, lines[i], Align::LEFT, bg);
    return;
  }
  // A long title steps down to the body size before anything is cut.
  Font *tf = measure(f_.title, m.now_title) <= 220 ? f_.title : f_.body;
  const std::string title = fit_phrase(tf, m.now_title, 220);
  text(d, tf, 26, y + 45, fg, title, Align::LEFT, bg);
  std::string sub = m.now_body;
  if (!m.now_detail.empty())
    sub += (sub.empty() ? "" : " · ") + m.now_detail;
  const int room = 374 - 26 - measure(tf, title) - 16;
  // The detail (a time) gives way before the body is cut.
  if (measure(f_.small, sub) > room && !m.now_body.empty())
    sub = m.now_body;
  if (room > 40)
    // Black, not muted: small grey text on the grey band all but vanished
    // ("6 · English" - the grade is the point of the line).
    text(d, f_.small, 374, y + 44, alarm ? WH : K, fit_phrase(f_.small, sub, room), Align::RIGHT, bg);
}

// Today 6:00-22:00 as a track: the elapsed part darker, events as dark
// blocks, a black needle at "now". The needle moves with the grey frame,
// which the UI renews every half hour.
void AtlasSkin::day_track_(Display &d, const Model &m, int y) {
  const float nh = m.hour + m.minute / 60.0f;
  fill_round(d, 16, y, 368, 10, 5, TRACK);
  const int xn = (int) std::lround(day_x(nh));
  if (xn > 22)
    fill_round(d, 16, y, xn - 16, 10, 5, DONE);
  for (const auto &e : m.events) {
    const int x0 = (int) std::lround(day_x(e.start_h)), x1 = (int) std::lround(day_x(e.end_h));
    fill_round(d, x0, y - 2, std::max(6, x1 - x0), 14, 3, EVENT);
  }
  if (nh >= 6 && nh <= 22) {
    vline(d, xn, y - 7, y + 16, K, 2);
    fill_circle(d, xn, y - 8, 3, K);
  }
  for (int h = 6; h <= 21; h += 3)
    text(d, f_.small, (int) std::lround(day_x(h)), y + 30, MUTED, std::to_string(h), h == 6 ? Align::LEFT : Align::CENTER);
}

// ---------------------------------------------------------------------------
// TOMORROW. A full 16-grey page: big high, the hourly temperature as a grey
// area with a black line, rain as dark bars, the rain start marked.
void AtlasSkin::weather_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  std::string sun;
  if (!m.fc_sunrise.empty() && !m.fc_sunset.empty())
    sun = m.fc_sunrise + " – " + m.fc_sunset;
  top_(d, m, std::string(T.tomorrow) + " · " + m.fc_day + " " + m.fc_date);

  weather_icon(d, m.condition_icon.empty() ? "cloudy" : m.condition_icon, 60, 76, 28, grey_icon());
  if (fc_has_rain(m) && m.condition_icon.empty())
    weather_icon(d, "rainy", 60, 76, 28, grey_icon());
  const std::string hi = deg(m.fc_hi), lo_txt = deg(m.fc_lo);
  const int hero_right = 112 + measure(f_.hero, hi, -3);
  text(d, f_.hero, 112, 106, K, hi, Align::LEFT, paper(), -3);
  text(d, f_.temp, hero_right + 6, 106, MUTED, lo_txt);
  // The right column stops 12 px short of the temperatures: its label beside
  // the high, the times and the facts beside the low ("-7°" ran into the
  // wind). What does not fit there moves to the line under the summary.
  const int gap = 12, lo_right = hero_right + 6 + measure(f_.temp, lo_txt);
  std::vector<std::string> moved;
  std::string sun_moved;  // last: the wind matters more than the sun
  const std::string sun_label = upper(T.sunrise) + " · " + upper(T.sunset);
  if (!sun.empty()) {
    if (384 - measure(f_.label, sun_label, 1.2f) >= hero_right + gap && 384 - measure(f_.body, sun) >= lo_right + gap) {
      text(d, f_.label, 384, 54, MUTED, sun_label, Align::RIGHT, paper(), 1.2f);
      text(d, f_.body, 384, 74, K, sun, Align::RIGHT);
    } else {
      sun_moved = lower(T.sunrise) + " " + m.fc_sunrise + ", " + lower(T.sunset) + " " + m.fc_sunset;
    }
  }
  // Wind with humidity, else the wind alone; humidity never stands there
  // without the wind, a bare "95%" says nothing.
  const std::string wind = m.fc_wind.empty() ? "" : cap_first(lower(T.wind)) + " " + m.fc_wind;
  const std::string hum = m.fc_humidity.empty() ? "" : lower(T.humidity) + " " + m.fc_humidity;
  const int room = 384 - lo_right - gap;
  if (!wind.empty() && !hum.empty() && measure(f_.small, wind + " · " + m.fc_humidity) <= room) {
    text(d, f_.small, 384, 96, MUTED, wind + " · " + m.fc_humidity, Align::RIGHT);
  } else if (!wind.empty() && measure(f_.small, wind) <= room) {
    text(d, f_.small, 384, 96, MUTED, wind, Align::RIGHT);
    if (!hum.empty())
      moved.push_back(hum);
  } else {
    if (!wind.empty())
      moved.push_back(lower_first(wind));
    if (!hum.empty())
      moved.push_back(hum);
  }

  text(d, f_.title, 16, 140, K, fit_phrase(f_.title, m.fc_summary, 368));
  // The detail, then the moved facts in order while they fit.
  if (!sun_moved.empty())
    moved.push_back(sun_moved);
  std::string detail = m.fc_detail;
  for (const auto &f : moved) {
    const std::string next = detail.empty() ? cap_first(f) : detail + " · " + f;
    if (measure(f_.small, next) > 368)
      break;
    detail = next;
  }
  text(d, f_.small, 16, 160, MUTED, fit_phrase(f_.small, detail, 368));

  // Chart, hours 6..24.
  const int cx0 = 16, cx1 = 384, top = 182, base = 262;
  auto X = [&](float h) { return cx0 + (h - 6.0f) / 18.0f * (cx1 - cx0); };
  float lo, hi_v;
  fc_range(m, lo, hi_v);
  const float span = std::max(4.0f, hi_v - lo);
  auto Y = [&](float t) { return base - 6 - (t - lo) / span * (base - top - 22); };
  std::vector<std::pair<float, float>> pts, area;
  area.push_back({X(6), (float) base});
  for (int i = 0; i <= 36; i++) {
    const float h = 6.0f + i * 0.5f;
    const float t = fc_temp_at(m, h);
    pts.push_back({X(h), Y(t)});
    area.push_back({X(h), Y(t)});
  }
  area.push_back({X(24), (float) base});
  fill_poly(d, area, AREA);
  // Rain: dark bars standing on the base line, scaled to the wettest hour.
  const float rmax = std::max(0.6f, fc_rain_max(m));
  for (int i = 0; i < 19; i++) {
    const float r = m.fc_rain[i];
    if (r < 0.05f)
      continue;
    const int hgt = std::max(3, (int) std::lround(r / rmax * 34));
    fill_rect(d, (int) std::lround(X(6 + i)) - 4, base - hgt, 8, hgt, EVENT);
  }
  polyline(d, pts, 2.0f, K);
  hline(d, cx0, cx1, base, K);
  // The warmest hour, labelled on the curve.
  const int pk = fc_peak_index(m);
  const float px = X(6 + pk), py = Y(m.fc_temp[pk]);
  fill_circle(d, px, py, 3.5f, K);
  text(d, f_.body, (int) std::lround(px), (int) std::lround(py) - 9, K, deg(m.fc_temp[pk]), Align::CENTER, AREA);
  if (!std::isnan(m.fc_rain_start_h) && m.fc_rain_start_h >= 6 && m.fc_rain_start_h <= 24) {
    const int rx = (int) std::lround(X(m.fc_rain_start_h));
    dotted_vline(d, rx, top, base, K, 2, 2);
    char b[8];
    const int rh = (int) m.fc_rain_start_h, rm = (int) std::lround((m.fc_rain_start_h - rh) * 60);
    snprintf(b, sizeof(b), "%d:%02d", rh, rm);
    text(d, f_.label, rx + 5, top + 8, K, upper(T.rain) + " " + b, Align::LEFT, paper(), 1.2f);
  }
  for (int h = 6; h <= 24; h += 3)
    text(d, f_.small, (int) std::lround(X(h)), 280, MUTED, std::to_string(h),
         h == 6 ? Align::LEFT : h == 24 ? Align::RIGHT : Align::CENTER);
}

// ---------------------------------------------------------------------------
// LISTENING. Black and white: the word, the seconds, the voice as bars.
void AtlasSkin::listen_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  steps_strip_(d, m, true);
  text(d, f_.big, 16, 64, K, T.listening);
  char b[8];
  snprintf(b, sizeof(b), "%d:%02d", m.listen_seconds / 60, m.listen_seconds % 60);
  text(d, f_.num, 384, 64, K, b, Align::RIGHT);
  fill_circle(d, 384 - measure(f_.num, b) - 14, 55, 5, K);
  const int n = (int) m.mic_history.size();
  for (int i = 0; i < n; i++) {
    const float v = std::max(0.0f, std::min(1.0f, m.mic_history[i]));
    const int h = 4 + (int) std::lround(v * 104);
    const int x = 16 + i * 4;
    fill_round(d, x, 152 - h / 2, 2, h, 1, K);
  }
  text(d, f_.body, 16, 238, K, std::string(T.speak_naturally) + ".");
  text(d, f_.small, 16, 256, MUTED, T.stop_when_quiet);
  keycap(d, f_.small, Sym::DOT, T.finish, 16, 288, Align::LEFT);
  keycap(d, f_.small, Sym::DOWN, T.cancel, 384, 288, Align::RIGHT);
}

// THINKING. What was heard, then the three steps; the running one is a black bar.
// The conversation steps in the top bar (uu::steps_strip), the same on the
// listening, thinking and answer screens.
void AtlasSkin::steps_strip_(Display &d, const Model &m, bool live) {
  steps_strip(d, f_.label, m, 384, 20, 16, live, K, paper(), 1.2f);
}

// The head THINK and ANSWER share, so the answer reads as written into the
// same page: the question on top, a rule under it, the steps beside the label.
void AtlasSkin::conv_head_(Display &d, const Model &m, bool live) {
  const Strings &T = *m.tr;
  text(d, f_.label, 16, 20, MUTED, upper(T.question), Align::LEFT, paper(), 1.2f);
  text(d, f_.body, 16, 42, K,
       fit_phrase(f_.body, subst(T.quoted, m.question.empty() ? std::string("…") : m.question), 368));
  hline(d, 16, 384, 54, K, 2);
  steps_strip_(d, m, live);
}

// THINK. The steps are in the top bar; the page itself just says what is
// happening, in words, where the answer will be written.
void AtlasSkin::think_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  conv_head_(d, m, true);
  text(d, f_.big, 16, 150, K, T.thinking);
  const int step = std::max(0, std::min(2, m.pipeline_step));
  text(d, f_.body, 16, 180, MUTED, std::string(T.steps[step]) + "…");
  keycap(d, f_.small, Sym::DOWN, T.cancel, 384, 288, Align::RIGHT);
}

// The answer's type follows its length: the largest size the whole answer
// fits at, so "Five." fills the page and a paragraph still fits. Chosen from
// the complete answer, never the part typed so far, so the size does not
// jump while it is being typed. Baselines keep the cap height ~16 px under
// the rule at every size.
AnswerType AtlasSkin::answer_type_(const Model &m) const {
  const bool facts = !m.facts.empty();
  const AnswerType types[] = {
      {f_.say_xl, 46, 105, 52, facts ? 3 : 4},
      {f_.say_l, 32, 95, 38, facts ? 4 : 5},
      {f_.say_m, 24, 90, 30, facts ? 5 : 6},
      {f_.text, 19, 84, 26, facts ? 6 : 8},
      // A long reply steps down once more before anything is cut.
      {f_.body, 15, 80, 20, facts ? 7 : 11},
  };
  return pick_answer_type(m, types, 5, ANS_W);
}

// ANSWER. The question small on top, the answer as large as it fits, key
// facts below.
void AtlasSkin::answer_(Display &d, const Model &m) {
  conv_head_(d, m, false);
  draw_answer(d, answer_type_(m), m, ANS_X, ANS_W, K, paper());
  if (m.facts.empty())
    return;
  hline(d, 16, 384, 240, RULE);
  // Columns share the width: two facts get half each, three a third.
  const size_t nf = std::min<size_t>(m.facts.size(), 3);
  const int cw = 368 / (int) nf;
  for (size_t i = 0; i < nf; i++) {
    const int x = 16 + (int) i * cw;
    text(d, f_.num, x, 272, K, fit(f_.num, m.facts[i].first, cw - 12, -0.5f), Align::LEFT, paper(), -0.5f);
    text(d, f_.small, x, 290, MUTED, fit_phrase(f_.small, m.facts[i].second, cw - 12));
  }
}

// TIMER. Black and white: the minutes huge, a bar that empties, the buttons.
void AtlasSkin::timer_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  top_(d, m, std::string(T.timer) + " · " + m.timer_name);
  // "7:32", not "07:32": a leading zero is noise on a kitchen timer.
  std::string left = mmss(m.timer_remaining);
  if (left.size() == 5 && left[0] == '0')
    left.erase(0, 1);
  fixed_digits(d, f_.timer, 200, 160, K, left);
  const float frac = std::max(0.0f, std::min(1.0f, timer_frac(m)));
  stroke_round(d, 40, 184, 320, 18, 9, K, 2);
  const int w = (int) std::lround(316 * frac);
  if (w >= 12)
    fill_round(d, 42, 186, w, 14, 7, K);
  std::string info;
  if (!m.timer_end.empty())
    info = subst(T.ends_at, m.timer_end);
  if (m.timer_total > 0)
    info += (info.empty() ? "" : "  ·  ") + subst(T.of_total, mmss(m.timer_total));
  text(d, f_.small, 200, 228, MUTED, info, Align::CENTER);
  keycap(d, f_.small, Sym::UP, "+1 min", 16, 288, Align::LEFT);
  keycap(d, f_.small, Sym::DOT, T.stop, 200, 288, Align::CENTER);
  keycap(d, f_.small, Sym::DOWN, T.pause, 384, 288, Align::RIGHT);
}

}  // namespace note4_ui
}  // namespace esphome
