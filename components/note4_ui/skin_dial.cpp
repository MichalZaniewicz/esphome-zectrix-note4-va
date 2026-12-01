#include "skin_dial.h"
#include "skin_efgh.h"

namespace esphome {
namespace note4_ui {

using namespace efgh;

// Secondary text on white: the lightest grey that still reads at 12 px.
static const Color MUTED = ink(80);

static const int ANS_X = 16, ANS_W = 368;
// The steps strip in the top bar: baseline, mark centre, tracking.
static const int STRIP_Y = 20, STRIP_CY = 16;
static const float STRIP_LS = 1.2f;

// Left edge of uu::steps_strip at the right margin, for the THINK live rect.
static int strip_left(Font *f, const Model &m) {
  return 384 - uu::steps_strip_width(f, m, STRIP_LS);
}

void DialSkin::draw(Display &d, Screen s, const Model &m) {
  switch (s) {
    case Screen::IDLE:
      this->idle_(d, m);
      break;
    case Screen::LISTEN:
      this->listen_(d, m);
      break;
    case Screen::THINK:
      this->think_(d, m);
      break;
    case Screen::ANSWER:
      this->answer_(d, m);
      break;
    case Screen::WEATHER:
      this->weather_(d, m);
      break;
    case Screen::TIMER:
      this->timer_(d, m);
      break;
  }
}

std::vector<Rect> DialSkin::live_regions(Screen s, const Model &m) const {
  switch (s) {
    case Screen::IDLE: {
      std::vector<Rect> r{{8, 46, 210, 210}};
      if (m.timer_active)
        r.push_back({316, 28, 60, 60});
      return r;
    }
    case Screen::LISTEN:
      return {{76, 30, 248, 254}};
    case Screen::THINK: {
      // The step (1 -> 2) changes the strip's marks and the step in words.
      const Strings &T = *m.tr;
      int w = 0;
      for (int i = 0; i < 3; i++)
        w = std::max(w, measure(f_body_, std::string(T.steps[i]) + "…"));
      const int sx = strip_left(f_label_, m) - 2;
      return {{sx, 4, 392 - sx, 22}, {12, 117, std::min(376, w + 8), 32}};
    }
    case Screen::ANSWER:
      return uu::answer_rects(this->answer_type_(m), m, ANS_X, ANS_W);
    case Screen::TIMER:
      return {{76, 26, 248, 252}};
    default:
      return {};
  }
}

// The conversation steps in the top bar of LISTEN, THINK and ANSWER.
void DialSkin::steps_(Display &d, const Model &m, bool live) {
  uu::steps_strip(d, f_label_, m, 384, STRIP_Y, STRIP_CY, live, ink(), paper(), STRIP_LS);
}

// The head THINK and ANSWER share, so the answer is written into the page
// that was thinking: the question on one line, a hairline under it.
void DialSkin::conv_head_(Display &d, const Model &m, bool live) {
  const Strings &T = *m.tr;
  text(d, f_label_, 16, STRIP_Y, ink(), upper(T.question), Align::LEFT, paper(), 1.5f);
  this->steps_(d, m, live);
  const std::string q = m.question.empty() ? std::string("…") : m.question;
  text(d, f_title_, 16, 46, ink(), fit_phrase(f_title_, subst(T.quoted, q), ANS_W));
  hline(d, 16, 384, 57, ink());
}

// "Thinking…" at the answer's largest size, where the answer's first line goes.
Font *DialSkin::thinking_font_(const Model &m) const {
  return measure(f_say_xl_, m.tr->thinking) <= ANS_W ? f_say_xl_ : f_say_l_;
}

// The answer's type follows its length: Barlow Condensed, like the dial's
// numerals, from a word or two down to a few sentences, then Barlow for a
// paragraph and a long reply. The first cap top sits ~16 px under the rule
// at every size; with key facts the lines stop above their sub-dials.
uu::AnswerType DialSkin::answer_type_(const Model &m) const {
  const bool facts = !m.facts.empty();
  const uu::AnswerType types[] = {
      {f_say_xl_, 46, 105, 50, facts ? 2 : 4},
      {f_say_l_, 34, 97, 38, facts ? 3 : 6},
      {f_head_, 28, 93, 32, facts ? 4 : 7},
      {f_body_, 19, 86, 25, facts ? 5 : 9},
      {f_text_, 14, 83, 18, facts ? 7 : 12},
  };
  return uu::pick_answer_type(m, types, 5, ANS_W);
}

// Small sub-dial: grey track (or a 1 px ring when it is live or on a 1-bit
// page), black arc, value in the middle, label under it.
void DialSkin::gauge_(Display &d, float cx, float cy, float r, float frac, const std::string &val,
                        const std::string &label, bool live) {
  if (live)
    ring(d, cx, cy, r, 1, ink());
  else
    ring(d, cx, cy, r, 5, tone(212));
  if (frac >= 0.999f)
    ring(d, cx, cy, r, 5, ink());
  else if (frac > 0.001f)
    arc(d, cx, cy, r, 5, TOP, TOP + frac * TAU_F, ink());
  if (!val.empty())
    text(d, f_num_, (int) cx, (int) cy + 5, ink(), val, Align::CENTER);
  if (!label.empty())
    text(d, f_label_, (int) cx, (int) (cy + r + 16), ink(), fit(f_label_, label, 76), Align::CENTER, paper(), 1.2f);
}

// ------------------------------------------------------------------ IDLE
void DialSkin::idle_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  const float cx = 112, cy = 150, R = 100;
  ring(d, cx, cy, R, 2, ink());
  for (int i = 0; i < 60; i++) {
    bool major = i % 5 == 0;
    seg(d, cx, cy, TOP + i * PI_F / 30, R - 4, R - (major ? 14 : 8), major ? 2.5f : 1, ink());
  }
  const int nums[3][2] = {{12, 0}, {6, 6}, {9, 9}};
  for (const auto &n : nums) {
    float a = TOP + n[1] / 12.0f * TAU_F;
    text(d, f_num_, (int) (cx + cosf(a) * (R - 28)), (int) (cy + sinf(a) * (R - 28) + 6), ink(), std::to_string(n[0]),
         Align::CENTER);
  }
  // date window at 3 o'clock
  stroke_rect(d, 149, 139, 37, 22, ink());
  text(d, f_label_, 168, 155, ink(), short_day(T, m.weekday) + " " + std::to_string(day_of(m.date)), Align::CENTER);

  float hh = (m.hour % 12) + m.minute / 60.0f, mm = m.minute + m.second / 60.0f;
  seg(d, cx, cy, TOP + hh / 12 * TAU_F, -10, 52, 7, ink(), true);
  seg(d, cx, cy, TOP + mm / 60 * TAU_F, -14, 84, 4, ink(), true);
  fill_circle(d, cx, cy, 6, ink());
  fill_circle(d, cx, cy, 2.2f, paper());

  // sub-dials: weather now, timer (or battery)
  float tf = std::isnan(m.temp_now) ? 0 : clampf((m.temp_now + 10) / 40, 0, 1);
  // A running timer ticks as 1-bit partials whose window (the bounding box of
  // the live rects) spans this sub-dial too: its track is drawn the way it
  // would look on the first tick, so it does not change between frames.
  this->gauge_(d, 262, 58, 26, tf, temp_str(m.temp_now), upper(first_part(m.condition)), m.timer_active);
  if (m.timer_active) {
    // Whole minutes: the page is refreshed once a minute for a timer (the
    // seconds are on the timer screen). Past 99 the number alone fits the dial.
    std::string left = uu::timer_minutes(m);
    if (measure(f_num_, left) > 42)
      left = std::to_string(uu::timer_minutes_left(m));
    this->gauge_(d, 346, 58, 26, timer_frac(m), left, upper(m.timer_name), true);
  } else if (m.battery >= 0) {
    this->gauge_(d, 346, 58, 26, m.battery / 100.0f, std::to_string(m.battery) + "%",
                 upper(m.charging ? T.charging : T.battery), false);
  }

  // next event
  text(d, f_label_, 236, 128, ink(), upper(T.next), Align::LEFT, paper(), 1.5f);
  if (m.next_time.empty() && m.next_title.empty()) {
    text(d, f_text_, 236, 154, ink(), fit(f_text_, T.nothing_more_today, 148));
  } else {
    text(d, f_big_, 236, 154, ink(), m.next_time);
    int tx = 236 + measure(f_big_, m.next_time) + 6;
    // A title too long for the line takes two beside the time, not an ellipsis.
    auto t = wrap_n(f_text_, m.next_title, 384 - tx, 2);
    if (t.size() > 1) {
      text(d, f_text_, tx, 146, ink(), t[0]);
      text(d, f_text_, tx, 162, ink(), t[1]);
    } else if (!t.empty()) {
      text(d, f_text_, tx, 154, ink(), t[0]);
    }
  }
  dotted_hline(d, 236, 384, 170, ink());

  this->now_card_(d, m);

  dotted_hline(d, 236, 384, 258, ink());
  // "07:31" -> "7:31"; and when the words do not fit, just the two times.
  auto hm = [](const std::string &s) { return s.size() == 5 && s[0] == '0' ? s.substr(1) : s; };
  std::vector<std::string> sun;
  if (!m.fc_sunrise.empty())
    sun.push_back(std::string(T.sunrise) + " " + hm(m.fc_sunrise));
  if (!m.fc_sunset.empty())
    sun.push_back(std::string(T.sunset) + " " + hm(m.fc_sunset));
  std::string line = join_dot(sun);
  if (measure(f_small_, line) > 148 && !m.fc_sunrise.empty() && !m.fc_sunset.empty())
    line = hm(m.fc_sunrise) + " – " + hm(m.fc_sunset);
  text(d, f_small_, 236, 282, MUTED, fit(f_small_, line, 148));
}

// The "Now" card between the dotted rules (236..384, 176..258).
void DialSkin::now_card_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  if (m.now_level == NowLevel::BRIEF) {
    text(d, f_label_, 236, 190, ink(), fit(f_label_, upper(T.now) + " · " + upper(T.day), 148), Align::LEFT, paper(), 1.5f);
    auto l = wrap_n(f_text_, brief_text(m), 148, 3);
    for (size_t i = 0; i < l.size(); i++)
      text(d, f_text_, 236, 212 + (int) i * 17, ink(), l[i]);
    return;
  }
  bool alarm = m.now_level == NowLevel::ALARM;
  Color fg = alarm ? paper() : ink();
  Color bg = alarm ? ink() : paper();
  if (alarm) {
    fill_round(d, 230, 176, 158, 82, 6, ink());
    text(d, f_label_, 240, 192, fg, fit(f_label_, upper(T.alarm) + " · " + upper(now_topic(T, m.now_icon)), 140), Align::LEFT, bg,
         1.5f);
  } else {
    text(d, f_label_, 236, 190, fg, upper(T.now), Align::LEFT, bg, 1.5f);
  }
  float ix = alarm ? 258 : 254;
  ring(d, ix, 226, 16, 2, fg);
  vector_icon(d, m.now_icon, ix, 226, 9, fg);
  int tx = alarm ? 282 : 280, tw = 384 - tx;
  auto t = wrap_n(f_title_, m.now_title, tw, 2);
  int y = t.size() > 1 ? 216 : 226;
  for (size_t i = 0; i < t.size(); i++)
    text(d, f_title_, tx, y + (int) i * 20, fg, t[i], Align::LEFT, bg);
  // Body and detail when both fit, else the body alone (fit_phrase).
  std::string sub = join_dot({m.now_body, m.now_detail}, ", ");
  if (measure(f_small_, sub) > tw)
    sub = fit_phrase(f_small_, m.now_body, tw);
  text(d, f_small_, tx, t.size() > 1 ? 252 : 244, alarm ? paper() : MUTED, sub, Align::LEFT, bg);
}

// ------------------------------------------------------------------ LISTEN
// A dial whose rim is the voice: the last 92 levels as radial bars, newest at
// 12 o'clock, a seconds hand sweeping the elapsed time. The steps take the
// top bar; the dial sits a little lower to keep clear of them.
void DialSkin::listen_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  const float cx = 200, cy = 156, R = 70;
  this->steps_(d, m, true);
  text(d, f_text_, 16, 42, ink(), fit(f_text_, std::string(T.speak_naturally) + ".", 116));
  // Black: listening is refreshed 1-bit, where a grey above ~96 turns white.
  auto hint_lines = wrap_n(f_small_, T.stop_when_quiet, 90, 2);
  for (size_t i = 0; i < hint_lines.size(); i++)
    text(d, f_small_, 16, 60 + (int) i * 15, ink(), hint_lines[i]);

  ring(d, cx, cy, R, 2, ink());
  for (int i = 0; i < 60; i++) {
    bool major = i % 5 == 0;
    seg(d, cx, cy, TOP + i * PI_F / 30, R - 4, R - (major ? 12 : 7), major ? 2 : 1, ink());
  }
  const size_t n = m.mic_history.size();
  for (size_t i = 0; i < n; i++) {
    float v = clampf(m.mic_history[i], 0, 1);
    float a = TOP + (float) (i + 1) / (float) n * TAU_F;
    seg(d, cx, cy, a, R + 5, R + 5 + 2 + v * 44, 2, ink());
  }
  float s = (m.listen_seconds % 60) / 60.0f;
  seg(d, cx, cy, TOP + s * TAU_F, -12, R - 16, 3, ink(), true);
  fill_circle(d, cx, cy, 6, ink());
  fill_circle(d, cx, cy, 2.2f, paper());

  fill_rect(d, (int) cx - 32, (int) cy - 36, 64, 15, paper());
  text(d, f_label_, (int) cx, (int) cy - 24, ink(), fit(f_label_, upper(T.listening), 60), Align::CENTER, paper(), 2);
  fill_rect(d, (int) cx - 34, (int) cy + 18, 68, 30, paper());
  stroke_rect(d, (int) cx - 34, (int) cy + 18, 68, 30, ink());
  fixed_digits(d, f_big_, (int) cx, (int) cy + 42, ink(), strip0(mmss(m.listen_seconds)));

  hint(d, f_small_, Sym::DOT, T.finish, 16, 290);
  hint(d, f_small_, Sym::DOWN, T.cancel, 384, 290, Align::RIGHT);
}

// ------------------------------------------------------------------ THINK
// The page the answer will be written into: the question on top, "Thinking…"
// where the answer's first line goes, the step in words under it.
void DialSkin::think_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  this->conv_head_(d, m, true);
  const int base = 105;  // the largest answer size's first baseline
  text(d, this->thinking_font_(m), ANS_X, base, ink(), T.thinking);
  const int st = clampi(m.pipeline_step, 0, 2);
  text(d, f_body_, ANS_X, base + 33, ink(), fit(f_body_, std::string(T.steps[st]) + "…", ANS_W));
  hint(d, f_small_, Sym::DOWN, T.cancel, 384, 290, Align::RIGHT);
}

// ------------------------------------------------------------------ ANSWER
// The question stays where it was while thinking; the answer takes the size
// its length allows, key facts as sub-dials below.
void DialSkin::answer_(Display &d, const Model &m) {
  this->conv_head_(d, m, false);
  uu::draw_answer(d, this->answer_type_(m), m, ANS_X, ANS_W, ink(), paper());

  for (size_t i = 0; i < m.facts.size() && i < 3; i++) {
    float cx = 72 + i * 128;
    const std::string &v = m.facts[i].first;
    // The thin-ring style: the answer is 1-bit, where the grey track would
    // break up into a double outline.
    this->gauge_(d, cx, 244, 26, fact_frac(v), fit(f_num_, v, 44), "", true);
    // Black: the answer is refreshed 1-bit, where a grey above ~96 turns white.
    text(d, f_small_, (int) cx, 290, ink(), fit(f_small_, m.facts[i].second, 120), Align::CENTER);
  }
}

// ------------------------------------------------------------------ WEATHER
// Tomorrow as a 24 h dial: grey night, rain as radial strokes, temperatures
// inside, a pointer where the rain starts.
void DialSkin::weather_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  const float cx = 138, cy = 158, R = 100;
  auto ang = [](float h) { return TOP + h / 24.0f * TAU_F; };
  float ss = parse_hm(m.fc_sunset), sr = parse_hm(m.fc_sunrise);
  if (!std::isnan(ss))
    arc(d, cx, cy, R - 6, 12, ang(ss), ang(24), tone(196));
  if (!std::isnan(sr))
    arc(d, cx, cy, R - 6, 12, ang(0), ang(sr), tone(196));
  ring(d, cx, cy, R, 1, ink());
  ring(d, cx, cy, R - 12, 1, ink());
  for (int h = 0; h < 24; h++)
    seg(d, cx, cy, ang(h), R, R + (h % 6 ? 4 : 8), h % 6 ? 1 : 2, ink());
  for (int h : {0, 6, 12, 18}) {
    float a = ang(h);
    text(d, f_num_, (int) (cx + cosf(a) * (R + 18)), (int) (cy + sinf(a) * (R + 18) + 5), ink(), std::to_string(h),
         Align::CENTER);
  }
  for (int h = 6; h < 24; h++) {
    float mm = fc_rain_at(m, h);
    if (mm > 0.02f)
      seg(d, cx, cy, ang(h + 0.5f), R - 19, R - 19 - clampf(mm * 32, 1, 28), 5, ink(), true);
  }
  for (int h : {6, 9, 12, 15, 18, 21}) {
    float a = ang(h);
    text(d, f_num_, (int) (cx + cosf(a) * 44), (int) (cy + sinf(a) * 44 + 5), ink(), temp_str(fc_temp_at(m, h)),
         Align::CENTER);
  }
  if (!std::isnan(m.fc_rain_start_h)) {
    float ra = ang(m.fc_rain_start_h);
    fill_poly(d,
              {{cx + cosf(ra) * (R + 2), cy + sinf(ra) * (R + 2)},
               {cx + cosf(ra - .07f) * (R + 13), cy + sinf(ra - .07f) * (R + 13)},
               {cx + cosf(ra + .07f) * (R + 13), cy + sinf(ra + .07f) * (R + 13)}},
              ink());
  }
  text(d, f_huge_, (int) cx, (int) cy + 6, ink(), temp_str(m.fc_hi), Align::CENTER);
  text(d, f_label_, (int) cx, (int) cy + 24, MUTED, "min " + temp_str(m.fc_lo), Align::CENTER);

  // Long weekday names ("poniedziałek", "Donnerstag") do not fit the headline
  // size in 120 px: step down to the text size instead of cutting the name.
  Font *head = measure(f_head_, m.fc_day) <= 120 ? f_head_ : f_text_;
  text(d, head, 272, 58, ink(), fit(head, m.fc_day, 120));
  // "tomorrow, 2 December", or the date alone when that does not fit (the
  // weekday above already says which day) rather than "2 Decem...".
  std::string when = lower(T.tomorrow) + ", " + m.fc_date;
  if (measure(f_small_, when) > 120)
    when = m.fc_date;
  text(d, f_small_, 272, 76, MUTED, fit(f_small_, when, 120));
  // Two lines for the summary instead of an ellipsis after one word; the
  // detail moves down by what the summary used and keeps one line.
  auto sum = wrap_n(f_text_, m.fc_summary, 120, 2);
  int sy = 104;
  for (const auto &l : sum) {
    text(d, f_text_, 272, sy, ink(), l);
    sy += 18;
  }
  text(d, f_small_, 272, sy, MUTED, fit_phrase(f_small_, m.fc_detail, 120));

  fill_rect(d, 272, 162, 16, 8, tone(196));
  text(d, f_small_, 296, 170, ink(), fit(f_small_, T.night, 96));
  thick_line(d, 280, 182, 280, 194, 5, ink(), true);
  text(d, f_small_, 296, 192, ink(), fit(f_small_, T.rain_per_hour, 96));
  text(d, f_num_, 280, 214, ink(), temp_str(fc_temp_at(m, 12)), Align::CENTER);
  text(d, f_small_, 296, 214, ink(), fit(f_small_, T.temperature, 96));
  fill_poly(d, {{274, 226}, {286, 226}, {280, 236}}, ink());
  text(d, f_small_, 296, 236, ink(), fit(f_small_, T.rain_starts, 96));

  std::vector<std::string> p;
  if (!m.fc_wind.empty())
    p.push_back(std::string(T.wind) + " " + m.fc_wind);
  if (!m.fc_humidity.empty())
    p.push_back(m.fc_humidity);
  std::string facts = join_dot(p);
  if (measure(f_small_, facts) > 112 && p.size() > 1 && measure(f_small_, p[0]) <= 112)
    facts = p[0];  // the wind alone rather than "Wind 28 km/h NW · ..."
  text(d, f_small_, 272, 284, MUTED, fit(f_small_, facts, 120));
}

// ------------------------------------------------------------------ TIMER
void DialSkin::timer_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  const float cx = 200, cy = 152, R = 112;
  ring(d, cx, cy, R, 2, ink());
  for (int i = 0; i < 60; i++) {
    bool major = i % 6 == 0;
    seg(d, cx, cy, TOP + i * PI_F / 30, R - 4, R - (major ? 16 : 9), major ? 2.5f : 1, ink());
  }
  // ten numerals spread over the full time, shown where they are whole minutes
  float total_min = m.timer_total / 60.0f;
  for (int i = 0; i < 10; i++) {
    float v = i * total_min / 10.0f;
    if (i > 0 && (total_min <= 0 || fabsf(v - roundf(v)) > 0.01f))
      continue;
    float a = TOP + i / 10.0f * TAU_F;
    text(d, f_num_, (int) (cx + cosf(a) * (R - 30)), (int) (cy + sinf(a) * (R - 30) + 5), ink(),
         std::to_string((int) lroundf(v)), Align::CENTER);
  }
  float fr = timer_frac(m);
  if (fr >= 0.999f)
    ring(d, cx, cy, R + 6, 6, ink());
  else if (fr > 0.001f)
    arc(d, cx, cy, R + 6, 6, TOP, TOP + fr * TAU_F, ink());
  seg(d, cx, cy, TOP + fr * TAU_F, -16, R - 22, 3, ink(), true);
  fill_circle(d, cx, cy, 7, ink());
  fill_circle(d, cx, cy, 2.6f, paper());

  text(d, f_label_, (int) cx, (int) cy - 34, ink(), fit(f_label_, upper(m.timer_name), 120), Align::CENTER, paper(), 2);
  // The readout sits 12 px above where the numerals of a 10-minute dial ("4",
  // "6") would touch its bottom corners.
  fill_rect(d, 155, 169, 90, 30, paper());
  stroke_rect(d, 154, 168, 92, 31, ink());
  fixed_digits(d, f_big_, (int) cx, (int) cy + 40, ink(), strip0(mmss(m.timer_remaining)));

  hint(d, f_small_, Sym::UP, "+1 min", 16, 290);
  hint(d, f_small_, Sym::DOT, T.stop, 200, 290, Align::CENTER);
  hint(d, f_small_, Sym::DOWN, T.pause, 384, 290, Align::RIGHT);
}

}  // namespace note4_ui
}  // namespace esphome
