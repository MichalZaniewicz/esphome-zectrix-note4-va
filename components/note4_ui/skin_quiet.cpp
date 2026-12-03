#include "skin_quiet.h"
#include "skin_efgh.h"

namespace esphome {
namespace note4_ui {

using namespace efgh;

namespace {
// Whispers on the 16-grey pages (day, forecast): the lightest grey that still
// reads at 12-13 px on the panel. Conversation screens are 1-bit, so they use
// black outright.
const Color MUTED = ink(80);
// Hairline under the clock: grey on 16 greys, black on a 1-bit partial (a
// tone would turn into a dotted raster there).
const Color RULE = ink(150);

const int ANS_X = 16, ANS_W = 368;
// The top line: the day page's date sits on this baseline; on LISTEN, THINK
// and ANSWER the conversation steps do. Marks on Instrument Sans 13's x-height.
const int TOP_Y = 36, STRIP_CY = 32;
// The home screen's footer: room kept on the right for a running timer, the
// width of its live rect.
const int TIMER_W = 150;

// Left edge of uu::steps_strip at the right margin, for the THINK live rect.
int strip_left(Font *f, const Model &m) {
  return 384 - uu::steps_strip_width(f, m, 0, false);
}
}  // namespace

void QuietSkin::draw(Display &d, Screen s, const Model &m) {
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

std::vector<Rect> QuietSkin::live_regions(Screen s, const Model &m) const {
  switch (s) {
    case Screen::IDLE: {
      std::vector<Rect> r{{8, 52, 384, 128}};
      if (m.timer_active)
        r.push_back({384 - TIMER_W - 2, 280, TIMER_W + 4, 18});  // the footer's minutes, once a minute
      return r;
    }
    case Screen::LISTEN:
      return {{12, 90, 376, 120}, {150, 224, 100, 22}};
    case Screen::THINK: {  // the step (1 -> 2): the strip's marks, the step in words
      const int sx = strip_left(f_small_, m) - 2;
      return {{sx, 22, 388 - sx, 20}, {12, 156, 376, 20}};
    }
    case Screen::ANSWER:
      return uu::answer_rects(this->answer_type_(m), m, ANS_X, ANS_W);
    case Screen::TIMER:
      return {{16, 76, 368, 124}, {12, 216, 376, 10}};
    default:
      return {};
  }
}

// ------------------------------------------------------------------ IDLE
void QuietSkin::idle_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  text(d, f_small_, 16, TOP_Y, MUTED, fit(f_small_, cap_first(m.weekday) + ", " + m.date, 200));
  std::string w = temp_str(m.temp_now);
  if (!m.condition.empty())
    w += " · " + lower(first_part(m.condition));
  text(d, f_small_, 384, TOP_Y, MUTED, fit(f_small_, w, 160), Align::RIGHT);

  fixed_digits(d, f_huge_, 12 + measure(f_huge_, "00:00") / 2, 170, ink(), hhmm(m.hour, m.minute));
  hline(d, 16, 384, 192, RULE);

  this->now_line_(d, m);

  // The footer, whispered: the next event on the left; on the right the timer
  // or, without one, how to ask.
  const int FOOT_Y = 294;
  int right_x;
  if (m.timer_active) {
    // Whole minutes: the page is refreshed once a minute for a timer (the
    // live rect below); the seconds are on the timer screen.
    right_x = 384 - TIMER_W;
    const std::string mins = uu::timer_minutes(m);
    const int mw = measure(f_small_, mins);
    text(d, f_small_, 384, FOOT_Y, ink(), mins, Align::RIGHT);
    text(d, f_small_, 384 - mw - 8, FOOT_Y, MUTED, fit(f_small_, cap_first(m.timer_name), TIMER_W - mw - 8),
         Align::RIGHT);
  } else {
    // With the wake word off, the button is the way in.
    const std::string hint =
        m.listening ? std::string(T.say) + " " + subst(T.quoted, m.wake_word) + " " + T.and_ask : std::string(T.press_ok);
    const std::string h = fit(f_small_, hint, 180);
    right_x = 384 - measure(f_small_, h);
    text(d, f_small_, 384, FOOT_Y, MUTED, h, Align::RIGHT);
  }
  const int left_w = right_x - 20 - 16;
  if (m.next_time.empty() && m.next_title.empty()) {
    text(d, f_small_, 16, FOOT_Y, MUTED, fit(f_small_, T.nothing_more_today, left_w));
  } else {
    const std::string t = fit(f_small_, m.next_time, left_w);
    text(d, f_small_, 16, FOOT_Y, ink(), t);
    const int tx = 16 + measure(f_small_, t) + (t.empty() ? 0 : 8);
    text(d, f_small_, tx, FOOT_Y, MUTED, fit(f_small_, m.next_title, 16 + left_w - tx));
  }
}

// Under the clock, one thing across the width: the day's brief as a quoted
// sentence in italics, or what needs doing now. An alarm is the only black
// block quiet ever draws.
void QuietSkin::now_line_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  const int x = 16, w = 368;
  if (m.now_level == NowLevel::BRIEF) {
    const std::string s = subst(T.quoted, brief_text(m));
    const auto two = wrap(f_italic_, s, w);
    if (two.size() <= 2) {
      text(d, f_tiny_, x, 214, MUTED, uu::brief_label(m));
      for (size_t i = 0; i < two.size(); i++)
        text(d, f_italic_, x, 240 + (int) i * 26, ink(), two[i]);
      return;
    }
    // A long brief: three lines of the upright 22. "Today" goes (a home
    // screen is about today) to give them air; "Tomorrow" has to stay.
    const bool tomorrow = uu::brief_label(m) == std::string(T.tomorrow);
    if (tomorrow)
      text(d, f_tiny_, x, 214, MUTED, uu::brief_label(m));
    const int y0 = tomorrow ? 236 : 226, pitch = tomorrow ? 20 : 22;
    const auto three = wrap_n(f_say_s_, s, w, 3);
    for (size_t i = 0; i < three.size(); i++)
      text(d, f_say_s_, x, y0 + (int) i * pitch, ink(), three[i]);
    return;
  }
  const bool alarm = m.now_level == NowLevel::ALARM;
  const Color bg = alarm ? ink() : paper();
  const Color fg = alarm ? paper() : ink();
  const Color dim = alarm ? paper() : MUTED;
  int tx = x, tw = w;
  if (alarm) {
    fill_rect(d, 8, 200, 384, 80, ink());
    tx = 20;
    tw = 360;
  }
  text(d, f_tiny_, tx, 214, dim, alarm ? T.alarm : T.now, Align::LEFT, bg);
  text(d, f_body_, tx, 244, fg, fit_phrase(f_body_, m.now_title, tw), Align::LEFT, bg);
  const std::string sub = m.now_body.empty() ? m.now_detail : m.now_body;
  text(d, f_small_, tx, 266, dim, fit_phrase(f_small_, sub, tw), Align::LEFT, bg);
}

// ------------------------------------------------------------------ LISTEN
// Just the voice: a thin waveform in the middle, the rest whispered. The
// conversation steps sit on the top line, where the day page has its date.
// Everything is black: conversation screens are refreshed 1-bit.
void QuietSkin::listen_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  uu::steps_strip(d, f_small_, m, 384, TOP_Y, STRIP_CY, true, ink(), paper(), 0, false);
  text(d, f_italic_, 200, 72, ink(), T.listening, Align::CENTER);
  for (size_t i = 0; i < m.mic_history.size(); i++) {
    float v = clampf(m.mic_history[i], 0, 1);
    int h = std::max(2, (int) lroundf(2 + v * 110));
    fill_rect(d, 16 + (int) i * 4, 150 - h / 2, 2, h, ink());
  }
  char b[8];
  snprintf(b, sizeof(b), "%d:%02d", m.listen_seconds / 60, m.listen_seconds % 60);
  text(d, f_small_, 200, 240, ink(), b, Align::CENTER);
  text(d, f_tiny_, 200, 266, ink(), fit(f_tiny_, std::string(T.speak_naturally) + ". " + T.stop_when_quiet, 368),
       Align::CENTER);
  text(d, f_small_, 200, 288, ink(), std::string(T.finish) + "          " + T.cancel, Align::CENTER);
}

// The head THINK and ANSWER share, so the answer is written into the page
// that was thinking: the steps on the top line, the question in italics, one
// hairline under it.
void QuietSkin::conv_head_(Display &d, const Model &m, bool live) {
  const Strings &T = *m.tr;
  uu::steps_strip(d, f_small_, m, 384, TOP_Y, STRIP_CY, live, ink(), paper(), 0, false);
  const std::string q = m.question.empty() ? std::string("…") : m.question;
  text(d, f_italic_, ANS_X, 74, ink(), fit_phrase(f_italic_, subst(T.quoted, q), ANS_W));
  hline(d, ANS_X, ANS_X + ANS_W, 90, ink());
}

// ------------------------------------------------------------------ THINK
// The steps are on the top line; the page says what is happening, in words,
// where the answer will be written, "Thinking…" at the answer's largest size.
void QuietSkin::think_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  this->conv_head_(d, m, true);
  text(d, f_say_xl_, ANS_X, 139, ink(), fit(f_say_xl_, T.thinking, ANS_W));
  const int st = clampi(m.pipeline_step, 0, 2);
  text(d, f_small_, ANS_X, 170, ink(), std::string(T.steps[st]) + "…");
  text(d, f_small_, 200, 288, ink(), T.cancel, Align::CENTER);
}

// ------------------------------------------------------------------ ANSWER
// The answer's type follows its length: a word or two large, a sentence or a
// few at the body size, a paragraph a size down, a long reply in the small
// sans. Every size's first cap top sits 16 px under the hairline (y 106); the
// lines stop above the facts line (y 286) or the page edge.
uu::AnswerType QuietSkin::answer_type_(const Model &m) const {
  const bool facts = !m.facts.empty();
  const uu::AnswerType types[] = {
      {f_say_xl_, 46, 139, 52, 3},
      {f_body_, 28, 127, 33, 5},
      {f_say_s_, 22, 122, 27, facts ? 6 : 7},
      {f_small_, 13, 116, 18, facts ? 9 : 10},
  };
  return uu::pick_answer_type(m, types, 4, ANS_W);
}

void QuietSkin::answer_(Display &d, const Model &m) {
  this->conv_head_(d, m, false);
  uu::draw_answer(d, this->answer_type_(m), m, ANS_X, ANS_W, ink(), paper());
  std::vector<std::string> facts;
  for (const auto &f : m.facts)
    facts.push_back(f.second.empty() ? f.first : f.first + " " + f.second);
  text(d, f_small_, ANS_X, 286, ink(), fit(f_small_, join_dot(facts), ANS_W));
}

// ------------------------------------------------------------------ WEATHER
void QuietSkin::weather_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  text(d, f_small_, 16, TOP_Y, MUTED, fit(f_small_, std::string(T.tomorrow) + ", " + lower_name(T, m.fc_day), 368));
  // The high on 166, not 158: its numerals reach ~114 px up and nearly
  // touched the date line.
  std::string hi = temp_str(m.fc_hi), lo = "/ " + temp_str(m.fc_lo);
  text(d, f_huge_, 10, 166, ink(), hi);
  int w = measure(f_huge_, hi);
  int sx = std::max(236, 16 + w + measure(f_italic_, lo) + 16);
  // A wide pair ("-12° / -18°") leaves too narrow a column for the summary
  // ("Bez desz..."): the low then moves up and heads the column instead.
  const bool lo_on_top = 384 - sx < 120;
  if (lo_on_top)
    sx = std::max(236, 16 + w + 16);
  else
    text(d, f_italic_, 16 + w, 166, MUTED, lo);
  // Summary wraps (up to three lines, the column is narrow) rather than ending
  // in an ellipsis, block centred on the high's middle; the detail follows
  // under it for as long as it stays clear of the chart.
  auto sum = wrap_n(f_body_, m.fc_summary, 384 - sx, 3);
  int sy = 110 - 13 * ((int) sum.size() - 1);
  if (lo_on_top)
    text(d, f_italic_, sx, sy - 30, MUTED, lo);
  for (const auto &l : sum) {
    text(d, f_body_, sx, sy, ink(), l);
    sy += 26;
  }
  for (const auto &l : wrap_n(f_small_, m.fc_detail, 384 - sx, 2)) {
    if (sy - 4 > 182)
      break;
    text(d, f_small_, sx, sy - 4, MUTED, l);
    sy += 17;
  }

  float tlo, thi;
  fc_temp_range(m, tlo, thi);
  float span = std::max(thi - tlo, 5.0f);
  auto X = [](float h) { return 16 + (h - 6) / 18.0f * 368; };
  auto Y = [&](float v) { return 230 - (v - tlo) / span * 36; };
  std::vector<std::pair<float, float>> pts, poly;
  for (int k = 0; k <= 72; k++) {
    float h = 6 + k * 0.25f;
    pts.push_back({X(h), Y(fc_temp_at(m, h))});
  }
  poly.push_back({X(6), 236});
  poly.insert(poly.end(), pts.begin(), pts.end());
  poly.push_back({X(24), 236});
  fill_poly(d, poly, tone(236));
  polyline(d, pts, 1.5f, ink());
  for (int h = 6; h <= 24; h++) {
    int bh = std::min(30, (int) lroundf(fc_rain_at(m, h) * 24));
    if (bh > 0)
      fill_rect(d, (int) lroundf(X(h)) - 1, 262 - bh, 2, bh, tone(140));
  }
  // Hours and the footer a little higher than before: the footer's descenders
  // sat on the page edge.
  text(d, f_tiny_, (int) X(6), 276, MUTED, "6:00");
  text(d, f_tiny_, (int) X(12), 276, MUTED, "12:00", Align::CENTER);
  text(d, f_tiny_, (int) X(18), 276, MUTED, "18:00", Align::CENTER);
  text(d, f_tiny_, (int) X(24), 276, MUTED, "24:00", Align::RIGHT);

  std::vector<std::string> p;
  if (!m.fc_wind.empty())
    p.push_back(lower(T.wind) + " " + m.fc_wind);
  if (!m.fc_humidity.empty())
    p.push_back(lower(T.humidity) + " " + m.fc_humidity);
  if (!m.fc_sunset.empty())
    p.push_back(lower(T.sunset) + " " + m.fc_sunset);
  text(d, f_tiny_, 16, 293, MUTED, fit(f_tiny_, join_dot(p), 368));
}

// ------------------------------------------------------------------ TIMER
// Black throughout: the timer screen is refreshed 1-bit.
void QuietSkin::timer_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  text(d, f_italic_, 200, 64, ink(), fit(f_italic_, cap_first(m.timer_name), 360), Align::CENTER);
  fixed_digits(d, f_huge_, 200, 192, ink(), strip0(mmss(m.timer_remaining)));
  hline(d, 16, 384, 222, ink());
  fill_rect(d, 16, 221, (int) lroundf(368 * timer_frac(m)), 3, ink());
  if (!m.timer_end.empty())
    text(d, f_small_, 200, 250, ink(), subst(T.until, m.timer_end), Align::CENTER);
  text(d, f_small_, 200, 288, ink(), std::string("+1 min       ") + T.stop + "       " + T.pause, Align::CENTER);
}

}  // namespace note4_ui
}  // namespace esphome
