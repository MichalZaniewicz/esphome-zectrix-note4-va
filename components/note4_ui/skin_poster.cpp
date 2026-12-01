#include "skin_poster.h"
#include "skin_efgh.h"

namespace esphome {
namespace note4_ui {

using namespace efgh;

static const Color GREY_Q = tone(214);  // quarter circles, card fills
// Secondary text on white: the lightest grey that still reads at 12 px.
static const Color MUTED = ink(80);

static const int ANS_X = 16, ANS_W = 368;
// The steps strip in the top bar: baseline, mark centre, tracking.
static const int STRIP_Y = 20, STRIP_CY = 16;
static const float STRIP_LS = 1.0f;

// Left edge of uu::steps_strip at the right margin, for the THINK live rect.
static int strip_left(Font *f, const Model &m) {
  return 384 - uu::steps_strip_width(f, m, STRIP_LS);
}

void PosterSkin::draw(Display &d, Screen s, const Model &m) {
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

std::vector<Rect> PosterSkin::live_regions(Screen s, const Model &m) const {
  switch (s) {
    case Screen::IDLE: {
      // Just the digits: the panel refreshes the bounding box of all rects in
      // one 1-bit window, and anything grey inside it (the quarter circle,
      // the now card) would turn into an outline until the next grey frame.
      // A new day redraws the whole page, so the date needs no rect.
      std::vector<Rect> r{{24, 96, 176, 52}};
      if (m.timer_active)
        r.push_back({208, 242, 184, 52});  // minutes and bar, once a minute
      return r;
    }
    case Screen::LISTEN:
      return {{44, 106, 136, 48}, {12, 230, 376, 68}};
    case Screen::THINK: {
      // The step (1 -> 2) changes the strip's marks and the step in words.
      const Strings &T = *m.tr;
      int w = 0;
      for (int i = 0; i < 3; i++)
        w = std::max(w, measure(f_body_, std::string(T.steps[i]) + "…"));
      const int sx = strip_left(f_label_, m) - 2;
      return {{sx, 4, 392 - sx, 22}, {12, 126 + this->head_dy_(m), std::min(376, w + 8), 30}};
    }
    case Screen::ANSWER:
      return uu::answer_rects(this->answer_type_(m), m, ANS_X, ANS_W);
    case Screen::TIMER:
      return {{20, 56, 200, 200}, {232, 116, 156, 52}};
    default:
      return {};
  }
}

// The conversation steps in the top bar of LISTEN, THINK and ANSWER.
void PosterSkin::steps_(Display &d, const Model &m, bool live) {
  uu::steps_strip(d, f_label_, m, 384, STRIP_Y, STRIP_CY, live, ink(), paper(), STRIP_LS);
}

// The question in the head: Archivo Black is wide, so a question gets a
// second line before it is cut.
std::vector<std::string> PosterSkin::question_lines_(const Model &m) const {
  const std::string q = m.question.empty() ? std::string("…") : m.question;
  return wrap_n(f_head_, subst(m.tr->quoted, q), ANS_W, 2);
}

// How far a two-line question moves the rest of the page down.
int PosterSkin::head_dy_(const Model &m) const { return this->question_lines_(m).size() > 1 ? 24 : 0; }

// The head THINK and ANSWER share, so the answer is written into the page
// that was thinking: the question as a headline, the short black bar under it.
void PosterSkin::conv_head_(Display &d, const Model &m, bool live) {
  const Strings &T = *m.tr;
  text(d, f_label_, 16, STRIP_Y, ink(), upper(T.question), Align::LEFT, paper(), 1.5f);
  this->steps_(d, m, live);
  const auto q = this->question_lines_(m);
  for (size_t i = 0; i < q.size(); i++)
    text(d, f_head_, 16, 50 + (int) i * 24, ink(), q[i]);
  fill_rect(d, 16, 61 + this->head_dy_(m), 96, 6, ink());
}

// "Thinking…" at the answer's largest size, where the answer's first line goes.
Font *PosterSkin::thinking_font_(const Model &m) const {
  return measure(f_say_xl_, m.tr->thinking) <= ANS_W ? f_say_xl_ : f_say_l_;
}

// The answer's type follows its length: a word or two as a headline, a
// sentence a size down, a few sentences at the page's headline size, a
// paragraph in Archivo, a long reply smaller still. The first cap top sits
// ~15 px under the bar at every size. Each size takes the lines that fit
// above the page edge, or above the key facts' shapes (y 236).
uu::AnswerType PosterSkin::answer_type_(const Model &m) const {
  struct TypeSize {
    Font *font;
    int size, base, pitch, desc;  // desc: how far the descenders reach below the baseline
  };
  const TypeSize sizes[5] = {
      {f_say_xl_, 44, 113, 50, 10}, {f_say_l_, 30, 104, 36, 7}, {f_head_, 22, 98, 28, 5},
      {f_body_, 19, 96, 25, 5},     {f_bold_, 13, 91, 17, 3},
  };
  const int dy = this->head_dy_(m);
  const int bottom = m.facts.empty() ? 294 : 228;
  uu::AnswerType types[5];
  for (int i = 0; i < 5; i++) {
    const TypeSize &z = sizes[i];
    const int base = z.base + dy;
    types[i] = {z.font, z.size, base, z.pitch, std::max(1, 1 + (bottom - z.desc - base) / z.pitch)};
  }
  return uu::pick_answer_type(m, types, 5, ANS_W);
}

// ------------------------------------------------------------------ IDLE
void PosterSkin::idle_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  wedge(d, 400, 0, 92, PI_F / 2, PI_F, GREY_Q);

  // the big black circle with the clock
  fill_circle(d, 112, 122, 96, ink());
  text(d, f_small_, 112, 78, paper(), short_day(T, m.weekday) + " " + ddmm(m.date), Align::CENTER, ink(), 1.5f);
  fixed_digits(d, f_clock_, 112, 142, paper(), hhmm(m.hour, m.minute), ink());
  text(d, f_label_, 112, 174, paper(), fit(f_label_, upper(m.room), 150), Align::CENTER, ink(), 2);

  // weather now
  text(d, f_clock_, 224, 98, ink(), temp_str(m.temp_now));
  text(d, f_small_, 226, 120, ink(), fit_phrase(f_small_, m.condition, 158));
  if (!std::isnan(m.temp_hi) || !std::isnan(m.temp_lo))  // optional sensors: nothing to show without them
    text(d, f_small_, 226, 138, MUTED, temp_str(m.temp_hi) + " / " + temp_str(m.temp_lo));
  fill_rect(d, 226, 150, 158, 6, ink());

  // next event
  text(d, f_label_, 226, 176, ink(), upper(T.next), Align::LEFT, paper(), 1.5f);
  if (m.next_title.empty() && m.next_time.empty()) {
    text(d, f_head_, 226, 202, ink(), "—");
    text(d, f_bold_, 226, 221, ink(), fit(f_bold_, T.nothing_more_today, 158));
  } else {
    text(d, f_head_, 226, 202, ink(), m.next_time);
    int tx = 226 + measure(f_head_, m.next_time) + 8;
    if (!m.next_in.empty() && tx < 360)
      text(d, f_small_, tx, 202, MUTED, fit(f_small_, m.next_in, 384 - tx));
    text(d, f_bold_, 226, 221, ink(), fit(f_bold_, m.next_title, 158));
  }

  this->now_card_(d, m);

  // bottom right: black block, the running timer or the wake word
  fill_rect(d, 200, 236, 200, 64, ink());
  if (m.timer_active) {
    // Whole minutes: the page is refreshed once a minute for a timer (the
    // seconds are on the timer screen). The number at the numeral size, the
    // unit after it in the headline face; the bar sits beside the name so
    // "120 min" never runs into it.
    text(d, f_label_, 214, 254, paper(), fit(f_label_, upper(m.timer_name), 98), Align::LEFT, ink(), 1.5f);
    fill_rect(d, 320, 250, 64, 1, paper());
    fill_rect(d, 320, 248, (int) lroundf(64 * timer_frac(m)), 5, paper());
    const std::string tm = uu::timer_minutes(m);
    const size_t sp = tm.find(' ');
    const std::string num = tm.substr(0, sp);
    text(d, f_num_, 214, 289, paper(), num, Align::LEFT, ink());
    if (sp != std::string::npos)
      text(d, f_head_, 214 + measure(f_num_, num) + 6, 289, paper(), tm.substr(sp + 1), Align::LEFT, ink());
  } else {
    // With the wake word off, the button is the way in.
    text(d, f_label_, 214, 254, paper(), upper(m.listening ? T.say : T.press), Align::LEFT, ink(), 1.5f);
    text(d, f_head_, 214, 287, paper(), m.listening ? fit(f_head_, subst(T.quoted, m.wake_word), 172) : std::string("OK"),
         Align::LEFT, ink());
  }
}

// The "Now" card, bottom left (0,236 200x64).
void PosterSkin::now_card_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  bool alarm = m.now_level == NowLevel::ALARM;
  // A running timer ticks as 1-bit partials whose window spans this card
  // (live_regions): it is drawn white with a black frame then, which is what
  // the grey would become on the first tick anyway, so the card does not
  // change looks between the grey frame and the ticks.
  bool flat = !alarm && m.timer_active;
  Color bg = alarm ? ink() : (flat ? paper() : GREY_Q);
  Color fg = alarm ? paper() : ink();
  // an alarm is a black block; keep a white gap to the black timer block
  if (flat)
    stroke_rect(d, 0, 236, 197, 64, ink(), 2);
  else
    fill_rect(d, 0, 236, alarm ? 197 : 200, 64, bg);

  if (m.now_level == NowLevel::BRIEF) {
    text(d, f_label_, 14, 254, fg, fit(f_label_, upper(T.now) + " · " + upper(T.day), 170), Align::LEFT, bg, 1.5f);
    auto lines = wrap_n(f_small_, brief_text(m), 174, 2);
    for (size_t i = 0; i < lines.size(); i++)
      text(d, f_small_, 14, 272 + (int) i * 15, fg, lines[i], Align::LEFT, bg);
    return;
  }

  std::string lab = upper(alarm ? T.alarm : T.now) + " · " + upper(now_topic(T, m.now_icon));
  text(d, f_label_, 14, 254, fg, fit(f_label_, lab, 170), Align::LEFT, bg, 1.5f);
  // the icon is a solid circle with the symbol cut out of it
  fill_circle(d, 32, 278, 16, fg);
  bool grade = m.now_icon == "school" && !m.now_detail.empty() && m.now_detail.size() <= 3;
  if (grade)
    text(d, f_head_, 32, 286, bg, m.now_detail, Align::CENTER, fg);
  else
    vector_icon(d, m.now_icon, 32, 278, 10, bg);
  text(d, f_bold_, 56, 274, fg, fit(f_bold_, m.now_title, 136), Align::LEFT, bg);
  // Body and detail when both fit, else the body alone (fit_phrase).
  std::string sub = grade ? m.now_body : join_dot({m.now_body, m.now_detail}, ", ");
  if (measure(f_small_, sub) > 136)
    sub = fit_phrase(f_small_, m.now_body, 136);
  text(d, f_small_, 56, 289, fg, sub, Align::LEFT, bg);
}

// ------------------------------------------------------------------ LISTEN
// The clock circle becomes the recorder: elapsed time inside, the voice as a
// black band of bars along the bottom edge. The steps take the top bar, so
// the circle and its column sit a little lower than on the page of the day.
void PosterSkin::listen_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  this->steps_(d, m, true);
  fill_circle(d, 112, 128, 96, ink());
  text(d, f_label_, 112, 94, paper(), fit(f_label_, upper(T.listening), 150), Align::CENTER, ink(), 2);
  fixed_digits(d, f_timer_, 112, 148, paper(), strip0(mmss(m.listen_seconds)), ink());
  fill_circle(d, 112, 172, 5, paper());

  // The column stays centred on the circle whether the headline takes one
  // line or two.
  auto sp = wrap_n(f_head_, std::string(T.speak_naturally) + ".", 158, 2);
  const int y0 = sp.size() > 1 ? 110 : 122;
  for (size_t i = 0; i < sp.size(); i++)
    text(d, f_head_, 226, y0 + (int) i * 24, ink(), sp[i]);
  const int bar = y0 + (int) (sp.size() - 1) * 24 + 14;
  fill_rect(d, 226, bar, 158, 6, ink());
  auto l = wrap_n(f_bold_, T.stop_when_quiet, 158, 2);
  for (size_t i = 0; i < l.size(); i++)
    text(d, f_bold_, 226, bar + 24 + (int) i * 17, ink(), l[i]);
  hint(d, f_small_, Sym::DOT, T.finish, 226, 220);
  hint(d, f_small_, Sym::DOWN, T.cancel, 384, 220, Align::RIGHT);

  for (size_t i = 0; i < m.mic_history.size(); i++) {
    float v = clampf(m.mic_history[i], 0, 1);
    int h = std::max(2, (int) lroundf(2 + v * 58));
    fill_rect(d, 16 + (int) i * 4, 264 - h / 2, 2, h, ink());
  }
}

// ------------------------------------------------------------------ THINK
// The page the answer will be written into: the question on top, "Thinking…"
// where the answer's first line goes, the step in words under it.
void PosterSkin::think_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  this->conv_head_(d, m, true);
  const int base = 113 + this->head_dy_(m);  // the largest answer size's first baseline
  text(d, this->thinking_font_(m), ANS_X, base, ink(), T.thinking);
  const int st = clampi(m.pipeline_step, 0, 2);
  text(d, f_body_, ANS_X, base + 34, ink(), fit(f_body_, std::string(T.steps[st]) + "…", ANS_W));

  // A plain hint, as on the other screens: a black half-disc carrying it
  // outweighed the page and the words on it (tried 2026-11-30).
  hint(d, f_small_, Sym::DOWN, T.cancel, 384, 290, Align::RIGHT);
}

// ------------------------------------------------------------------ ANSWER
// The question stays where it was while thinking; the answer takes the size
// its length allows, key facts as shapes below.
void PosterSkin::answer_(Display &d, const Model &m) {
  this->conv_head_(d, m, false);
  uu::draw_answer(d, this->answer_type_(m), m, ANS_X, ANS_W, ink(), paper());

  // key facts as shapes: solid circle, grey square, ring
  for (size_t i = 0; i < m.facts.size() && i < 3; i++) {
    int x0 = 16 + (int) i * 124, cx = x0 + 26, cy = 262;
    std::string v = fit(f_val_, m.facts[i].first, 46);
    if (i == 0) {
      fill_circle(d, cx, cy, 26, ink());
      text(d, f_val_, cx, cy + 5, paper(), v, Align::CENTER, ink());
    } else if (i == 1) {
      // Light grey: on a 1-bit refresh a mid grey under text becomes a dot
      // raster; a light one turns into a clean outlined square.
      fill_rect(d, cx - 24, cy - 24, 48, 48, GREY_Q);
      text(d, f_val_, cx, cy + 5, ink(), v, Align::CENTER, GREY_Q);
    } else {
      ring(d, cx, cy, 24.5f, 3, ink());
      text(d, f_val_, cx, cy + 5, ink(), v, Align::CENTER);
    }
    auto lab = wrap_n(f_label_, upper(m.facts[i].second), 58, 2);
    int y0 = lab.size() > 1 ? cy - 2 : cy + 4;
    for (size_t j = 0; j < lab.size(); j++)
      text(d, f_label_, x0 + 60, y0 + (int) j * 12, ink(), lab[j], Align::LEFT, paper(), 0.5f);
  }
}

// ------------------------------------------------------------------ WEATHER
// Tomorrow: a huge temperature, a grey cloud, hours as black circles whose
// size is the temperature, grey bars for rain.
void PosterSkin::weather_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  text(d, f_label_, 16, 30, ink(), fit(f_label_, upper(T.tomorrow) + " · " + upper(m.fc_day), 368), Align::LEFT, paper(), 1.5f);
  std::string hi = temp_str(m.fc_hi);
  text(d, f_huge_, 8, 132, ink(), hi, Align::LEFT, paper(), -4);
  int w = measure(f_huge_, hi, -4);
  text(d, f_num_, 14 + w, 132, MUTED, temp_str(m.fc_lo));
  // A wide pair ("-12° -18°") puts the low right above the summary; it then
  // starts 6 px lower so the two do not touch.
  const int dy = 14 + w + measure(f_num_, temp_str(m.fc_lo)) > 236 ? 6 : 0;

  float total = fc_rain_total(m);
  if (total >= 0.2f) {
    Color g = tone(120);
    fill_circle(d, 290, 62, 22, g);
    fill_circle(d, 320, 50, 30, g);
    fill_circle(d, 352, 64, 20, g);
    fill_rect(d, 290, 62, 62, 22, g);
    for (int x : {298, 318, 338, 358})
      rot_rect(d, x, 96, 5, 18, 0.35f, ink());
  } else {
    fill_circle(d, 322, 64, 28, tone(120));
    for (int i = 0; i < 8; i++)
      seg(d, 322, 64, i * PI_F / 4, 36, 46, 4, ink());
  }
  // A summary that needs two lines gets them; the detail then gives way (the
  // chart below shows the rain anyway) instead of both ending in an ellipsis.
  auto sum = wrap_n(f_bold_, m.fc_summary, 148, 2);
  if (sum.size() > 1) {
    text(d, f_bold_, 236, 138 + dy, ink(), sum[0]);
    text(d, f_bold_, 236, 154 + dy, ink(), sum[1]);
  } else {
    text(d, f_bold_, 236, 142 + dy, ink(), sum.empty() ? std::string() : sum[0]);
    text(d, f_small_, 236, 158 + dy, MUTED, fit_phrase(f_small_, m.fc_detail, 148));
  }

  float lo, hi_t;
  fc_temp_range(m, lo, hi_t);
  float span = std::max(hi_t - lo, 1.0f);
  const int hrs[7] = {6, 9, 12, 15, 18, 21, 24};
  float sums[7] = {0};
  float maxsum = 0;
  for (int i = 0; i < 6; i++) {
    for (int q = hrs[i]; q < hrs[i] + 3; q++)
      sums[i] += fc_rain_at(m, q);
    maxsum = std::max(maxsum, sums[i]);
  }
  float k = maxsum > 0 ? std::min(16.0f, 36.0f / maxsum) : 16.0f;
  for (int i = 0; i < 7; i++) {
    int h = hrs[i], cx = 40 + i * 53, cy = 196;
    float v = fc_temp_at(m, h);
    float r = 7 + (v - lo) / span * 16;
    fill_circle(d, cx, cy, r, ink());
    std::string t = temp_str(v);
    if (r > 14)
      text(d, f_val_, cx, cy + 5, paper(), t, Align::CENTER, ink());
    else
      text(d, f_label_, cx, (int) (cy - r - 4), ink(), t, Align::CENTER);
    if (h < 24 && sums[i] > 0.05f) {
      int bh = std::max(2, (int) lroundf(sums[i] * k));
      fill_rect(d, cx - 8, 262 - bh, 16, bh, tone(140));
    }
    text(d, f_label_, cx, 278, ink(), std::to_string(h), Align::CENTER);
  }
  hline(d, 16, 384, 262, ink());

  std::vector<std::string> parts;
  if (!m.fc_wind.empty())
    parts.push_back(std::string(T.wind) + " " + m.fc_wind);
  if (!m.fc_humidity.empty())
    parts.push_back(std::string(T.humidity) + " " + m.fc_humidity);
  if (!m.fc_sunset.empty())
    parts.push_back(std::string(T.sunset) + " " + m.fc_sunset);
  text(d, f_small_, 16, 296, MUTED, fit(f_small_, join_dot(parts), 368));
}

// ------------------------------------------------------------------ TIMER
void PosterSkin::timer_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  // No grey quarter in the corner here: this screen is refreshed 1-bit, where
  // a grey fill becomes a bare outline arc that looked like a stray mark.
  text(d, f_label_, 16, 30, ink(), fit(f_label_, upper(m.timer_name), 200), Align::LEFT, paper(), 1.5f);
  const float cx = 120, cy = 156;
  ring(d, cx, cy, 96.5f, 3, ink());
  float fr = timer_frac(m);
  if (fr >= 0.999f)
    fill_circle(d, cx, cy, 98, ink());
  else if (fr > 0)
    wedge(d, cx, cy, 98, TOP, TOP + fr * TAU_F, ink());

  // "7:32", not "07:32"; the digits keep their left edge on the column.
  const std::string left = strip0(mmss(m.timer_remaining));
  fixed_digits(d, f_timer_, 236 + measure(f_timer_, left.size() > 4 ? "00:00" : "0:00") / 2, 160, ink(), left);
  // Black: the timer is refreshed 1-bit, where a grey above ~96 turns white.
  text(d, f_bold_, 238, 186, ink(), subst(T.of_total, strip0(mmss(m.timer_total))));
  if (!m.timer_end.empty())
    text(d, f_bold_, 238, 206, ink(), subst(T.ends_at, m.timer_end));
  hint(d, f_small_, Sym::UP, "+1 min", 16, 290);
  hint(d, f_small_, Sym::DOT, T.stop, 120, 290);
  hint(d, f_small_, Sym::DOWN, T.pause, 236, 290);
}

}  // namespace note4_ui
}  // namespace esphome
