// Skin "tiles". Ported from note4-style.html (idleD, answerD, weatherD,
// timerD). LISTEN is one big black tile with the voice in white; THINK and
// ANSWER share one head, the question bubble over an answer tile.
//
// Live regions sit on white or black only, so the answer tile is white inside
// an outline (like the clock tile) instead of the mockup's flat grey 240:
// the line being typed is refreshed partially, in 1 bit.
#include "skin_tiles.h"

#include <algorithm>
#include <cmath>

namespace esphome {
namespace note4_ui {

using namespace uu;

namespace {

const Color K = ink(0);
const Color WH = ink(255);
// Secondary text on white: the darkest grey that still reads as grey.
const Color SOFT = grey(80);
const float PI_F = 3.14159265f;

// The answer tile: its top edge, the text inset 16 px from its inside.
const int TILE_Y = 72, ANS_X = 28, ANS_W = 344;
// The thinking tile's bottom, also the answer tile's least height, so a short
// answer is written into the same frame "Thinking…" stood in.
const int THINK_BOTTOM = 160;

// mm:ss without a leading zero ("7:32"), the timer screen's readout.
std::string m_ss(int s) {
  std::string t = mmss(s);
  if (t.size() == 5 && t[0] == '0')
    t.erase(0, 1);
  return t;
}

void umbrella(Display &d, float cx, float cy, Color c) {
  wedge(d, cx, cy, 7, PI_F, 2 * PI_F, c);
  thick_line(d, cx, cy, cx, cy + 7, 1.6f, c);
  arc(d, cx - 2.2f, cy + 7, 2.2f, 1.6f, 0, PI_F, c);
}

// "Now" card pictograms, drawn in a 30x38 box at (x, y).
void now_icon(Display &d, const std::string &icon, float x, float y, Color c, Color bg) {
  if (icon == "plant") {
    fill_ellipse(d, x + 9, y + 10, 5.5f, 10, -0.6f, c);
    fill_ellipse(d, x + 23, y + 10, 5.5f, 10, 0.6f, c);
    fill_rect(d, (int) x + 15, (int) y + 12, 2, 9, c);
    fill_poly(d, {{x + 4, y + 21}, {x + 28, y + 21}, {x + 24, y + 38}, {x + 8, y + 38}}, c);
  } else if (icon == "window") {
    stroke_round(d, (int) x + 2, (int) y + 2, 26, 34, 3, c, 3);
    fill_rect(d, (int) x + 14, (int) y + 3, 2, 32, c);
    fill_rect(d, (int) x + 3, (int) y + 18, 24, 2, c);
    fill_poly(d, {{x + 17, y + 5}, {x + 26, y + 9}, {x + 26, y + 16}, {x + 17, y + 16}}, c);
  } else if (icon == "wind") {
    thick_line(d, x, y + 10, x + 22, y + 10, 3, c, true);
    arc(d, x + 22, y + 5, 5, 3, -PI_F / 2, PI_F / 2, c, true);
    thick_line(d, x + 4, y + 20, x + 28, y + 20, 3, c, true);
    thick_line(d, x, y + 30, x + 16, y + 30, 3, c, true);
    arc(d, x + 16, y + 35, 5, 3, -PI_F / 2, PI_F / 2, c, true);
  } else if (icon == "vacuum") {
    fill_circle(d, x + 15, y + 20, 14, c);
    ring(d, x + 15, y + 20, 8, 2, bg);
    fill_circle(d, x + 15, y + 20, 2.5f, bg);
  } else if (icon == "school") {
    fill_poly(d, {{x, y + 14}, {x + 15, y + 6}, {x + 30, y + 14}, {x + 15, y + 22}}, c);
    fill_rect(d, (int) x + 7, (int) y + 17, 16, 11, c);
    thick_line(d, x + 27, y + 15, x + 27, y + 27, 2, c);
    fill_circle(d, x + 27, y + 28, 2.5f, c);
  } else if (icon == "flood") {
    fill_poly(d, {{x + 6, y + 20}, {x + 24, y + 20}, {x + 15, y + 3}}, c);
    fill_circle(d, x + 15, y + 23, 9.5f, c);
    thick_line(d, x + 1, y + 36, x + 29, y + 36, 2.5f, c, true);
  } else if (icon == "smoke") {
    fill_circle(d, x + 10, y + 29, 7, c);
    fill_circle(d, x + 20, y + 22, 8, c);
    fill_circle(d, x + 13, y + 12, 6, c);
    fill_circle(d, x + 21, y + 6, 4, c);
  } else if (icon == "brief") {
    fill_circle(d, x + 15, y + 19, 8, c);
    for (int i = 0; i < 8; i++) {
      float a = i * PI_F / 4;
      thick_line(d, x + 15 + std::cos(a) * 11, y + 19 + std::sin(a) * 11, x + 15 + std::cos(a) * 15,
                 y + 19 + std::sin(a) * 15, 2, c, true);
    }
  } else {
    fill_round(d, (int) x + 12, (int) y + 3, 6, 23, 3, c);
    fill_circle(d, x + 15, y + 33, 3.5f, c);
  }
}

}  // namespace

// ---------------------------------------------------------------------------
void TilesSkin::status_(Display &d, const Model &m, const std::string &left) {
  text(d, f_.m12, 16, 17, K, left);
  fill_round(d, 350, 6, 36, 15, 7, K);
  std::string b = m.battery >= 0 ? std::to_string(m.battery) : "–";
  if (m.charging)
    b = "+" + b;
  text(d, f_.m10, 368, 17, WH, b, Align::CENTER, K);
  std::string off;
  if (!m.wifi)
    off = "offline";
  else if (!m.ha)
    off = lower(m.tr->without) + " HA";
  if (!off.empty())
    text(d, f_.m11m, 342, 17, SOFT, off, Align::RIGHT);
}

// Conversation screens: the three steps take the battery's place, in the
// status bar's own lower case ("speech  Home Assistant  answer", each with
// its tick, dot or ring).
void TilesSkin::conv_status_(Display &d, const Model &m, bool live) {
  // Marks centred on the capitals (cap top 9, baseline 17).
  const int left = steps_strip(d, f_.m11m, m, 386, 17, 13, live, K, paper(), 0, false);
  text(d, f_.m12, 16, 17, K, fit(f_.m12, hhmm(m.hour, m.minute) + " · " + m.room, left - 16 - 14));
}

void TilesSkin::pill_(Display &d, int x, int y, int w, int h, const std::string &label, bool dark, Font *f) {
  const Color bg = dark ? K : tone(222);
  fill_round(d, x, y, w, h, h / 2, bg);
  text(d, f, x + w / 2, y + h / 2 + 5, dark ? WH : K, label, Align::CENTER, bg);
}

void TilesSkin::draw(Display &d, Screen s, const Model &m) {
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

std::vector<Rect> TilesSkin::live_regions(Screen s, const Model &m) const {
  switch (s) {
    case Screen::IDLE: {
      // Both inside the white clock tile (see idle_()).
      std::vector<Rect> r{{18, 40, 214, 74}};
      if (m.timer_active)
        r.push_back({22, 116, 208, 31});
      return r;
    }
    case Screen::LISTEN:
      return {{296, 42, 82, 38}, {14, 104, 372, 94}};
    case Screen::THINK:  // the steps in the status bar, the step in words
      return {{130, 4, 260, 18}, {24, 124, 352, 22}};
    case Screen::ANSWER:
      return answer_rects(answer_type_(m), m, ANS_X, ANS_W);
    case Screen::TIMER:
      return {{90, 36, 220, 220}};
    default:
      return {};
  }
}

// ---------------------------------------------------------------------------
// PAGE OF THE DAY. 16 greys, the clock ticking as partial 1-bit refreshes on
// top. The driver refreshes the union of the live rects as one window, and a
// 1-bit window over the grey tiles redrew them: their 4-bit digits came out
// with specks (the light tile outlines its anti-aliased edge pixels), the
// dark weather tile went from grey to black. So every live rect stays inside
// the white clock tile: a running timer is a black chip under the clock
// (whole minutes; the seconds are on the timer screen), and the clock is a
// 1-bit font, which a partial leaves exactly as the grey refresh drew it.
void TilesSkin::idle_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  // clock tile: white inside a grey ring
  fill_round(d, 10, 10, 228, 146, 18, tone(214));
  fill_round(d, 12, 12, 224, 142, 16, paper());
  const std::string date = cap_first(m.weekday) + ", " + m.date;
  text(d, f_.clock, 21, 104, K, hhmm(m.hour, m.minute), Align::LEFT, paper(), -3);
  if (m.timer_active) {
    // The chip takes the date's line; the date moves up, the room gives way.
    text(d, f_.m12, 24, 34, SOFT, fit(f_.m12, date, 200));
    timer_chip_(d, m);
  } else {
    text(d, f_.m12, 24, 34, SOFT, fit(f_.m12, m.room, 200));
    text(d, f_.m14m, 24, 136, SOFT, fit(f_.m14m, date, 206));
  }

  // weather tile
  const Color wt = tone(56);
  fill_round(d, 246, 10, 144, 146, 18, wt);
  if (m.condition_icon == "partlycloudy" || m.condition_icon.empty()) {
    sun(d, 346, 44, 15, 252, 215, false);
    cloud(d, 310, 66, 40, 250, 196, false);
  } else {
    IconStyle st;
    st.outline = false;
    st.cloud_top = 250;
    st.cloud_bottom = 196;
    st.sun_inner = 252;
    st.sun_outer = 215;
    st.sun_rays = false;
    st.line = WH;
    st.line_w = 2.5f;
    st.round = true;
    weather_icon(d, m.condition_icon, 316, 58, 40, st);
  }
  text(d, f_.temp, 258, 128, WH, deg(m.temp_now), Align::LEFT, wt, -1);
  if (!std::isnan(m.temp_hi) || !std::isnan(m.temp_lo))  // optional sensors: nothing to show without them
    text(d, f_.m13, 378, 126, WH, deg(m.temp_hi) + " / " + deg(m.temp_lo), Align::RIGHT, wt);
  text(d, f_.m11m, 258, 146, WH, fit_phrase(f_.m11m, m.condition, 124), Align::LEFT, wt);

  // next. Small text on the grey tiles is black: a mid grey on the fill
  // vanished on the panel.
  const Color tt = tone(226);
  fill_round(d, 10, 164, 120, 126, 18, tt);
  text(d, f_.m11, 22, 186, K, T.next, Align::LEFT, tt);
  if (!m.next_time.empty() || !m.next_title.empty()) {
    text(d, f_.next, 21, 220, K, m.next_time, Align::LEFT, tt, -1);
    auto t = wrap_lines(f_.m12m, m.next_title, 98, 2);
    for (size_t i = 0; i < t.size(); i++)
      text(d, f_.m12m, 22, 242 + (int) i * 15, K, t[i], Align::LEFT, tt);
    text(d, f_.m11m, 22, 276, K, fit(f_.m11m, m.next_in, 98), Align::LEFT, tt);
  } else {
    text(d, f_.next, 21, 220, K, "–", Align::LEFT, tt, -1);
    text(d, f_.m12m, 22, 242, K, fit(f_.m12m, T.free_day, 98), Align::LEFT, tt);
    text(d, f_.m11m, 22, 276, K, fit(f_.m11m, T.nothing_planned, 98), Align::LEFT, tt);
  }

  now_tile_(d, m);

  // tomorrow
  fill_round(d, 266, 164, 124, 126, 18, tt);
  text(d, f_.m11, 278, 186, K, T.tomorrow, Align::LEFT, tt);
  text(d, f_.next, 277, 220, K, deg(m.fc_hi) + " / " + deg(m.fc_lo), Align::LEFT, tt, -1);
  auto t = wrap_phrase(f_.m12m, m.fc_summary, 100, 2);
  for (size_t i = 0; i < t.size(); i++)
    text(d, f_.m12m, 278, 242 + (int) i * 15, K, t[i], Align::LEFT, tt);
  text(d, f_.m11m, 278, 276, K, fit_phrase(f_.m11m, m.fc_detail, 100), Align::LEFT, tt);
}

// A running timer under the clock: a black pill with a progress disc, the
// name and the whole minutes left. Pure black and white, refreshed partially.
void TilesSkin::timer_chip_(Display &d, const Model &m) {
  const int x = 22, y = 116, w = 204, h = 30;
  fill_round(d, x, y, w, h, h / 2, K);
  const float cx = x + 17, cy = y + h / 2.0f;
  ring(d, cx, cy, 7.5f, 1.5f, WH);
  const float fr = timer_frac(m);
  if (fr > 0.0f)
    wedge(d, cx, cy, 5.0f, TOP, TOP + fr * 2 * PI_F, WH);
  const std::string mins = timer_minutes(m);
  text(d, f_.m15, x + w - 14, y + 20, WH, mins, Align::RIGHT, K);
  const int nx = x + 32, room = x + w - 14 - measure(f_.m15, mins) - 10 - nx;
  text(d, f_.m13, nx, y + 20, WH, fit(f_.m13, m.timer_name, room), Align::LEFT, K);
}

// The "Now" card: TODO as the mockup (badge, pictogram, three lines), ALARM
// as a black tile, BRIEF the day's sentence.
void TilesSkin::now_tile_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  const int x = 138, y = 164, w = 120, h = 126;
  const Color tt = tone(226);
  if (m.now_level == NowLevel::BRIEF) {
    fill_round(d, x, y, w, h, 18, tt);
    text(d, f_.m11, x + 12, y + 22, K, brief_label(m), Align::LEFT, tt);
    auto lines = wrap_lines(f_.m12m, brief_text(m), 98, 5);
    for (size_t i = 0; i < lines.size(); i++)
      text(d, f_.m12m, x + 12, y + 44 + (int) i * 16, K, lines[i], Align::LEFT, tt);
    return;
  }
  const bool alarm = m.now_level == NowLevel::ALARM;
  const Color bg = alarm ? K : tt, fg = alarm ? WH : K;
  fill_round(d, x, y, w, h, 18, bg);
  text(d, f_.m11, x + 12, y + 22, fg, alarm ? T.alarm : T.now, Align::LEFT, bg);
  fill_round(d, x + 94, y + 10, 18, 18, 9, alarm ? WH : K);
  text(d, f_.m12, x + 103, y + 24, alarm ? K : WH, "!", Align::CENTER, alarm ? WH : K);
  now_icon(d, m.now_icon, x + 12, y + 34, fg, bg);
  // Baselines 4 px higher than the mockup: the detail line's descenders touched
  // the bottom edge of the tile on the panel. A long title steps down a size
  // before it is cut.
  Font *tf = measure(f_.m15, m.now_title) <= 100 ? f_.m15 : f_.m13;
  text(d, tf, x + 12, y + 90, fg, fit(tf, m.now_title, 100), Align::LEFT, bg);
  text(d, f_.m12m, x + 12, y + 106, fg, fit_phrase(f_.m12m, m.now_body, 100), Align::LEFT, bg);
  text(d, f_.m10, x + 12, y + 119, fg, fit(f_.m10, m.now_detail, 100), Align::LEFT, bg);
}

// ---------------------------------------------------------------------------
// CONVERSATION. THINK and ANSWER share one head: the steps in the status bar,
// the question as a bubble on the right, a white tile under it that holds
// "Thinking…" and then the answer.
void TilesSkin::conv_head_(Display &d, const Model &m, bool live, int tile_bottom) {
  conv_status_(d, m, live);
  const Color qb = tone(220);
  const std::string q = fit(f_.m15, m.question.empty() ? std::string("…") : m.question, 350);
  const int qw = measure(f_.m15, q) + 30;
  fill_round(d, 390 - qw, 30, qw, 34, 17, qb);
  text(d, f_.m15, 390 - qw + 15, 52, K, q, Align::LEFT, qb);
  // Conversation screens are 1-bit: the mockup's grey ring is drawn as the
  // black outline it turned into anyway.
  stroke_round(d, 10, TILE_Y, 380, tile_bottom - TILE_Y, 20, K, 2);
}

// The answer's type follows its length: the largest size the whole answer
// fits at, chosen from the complete answer so it never changes while typed.
// Baselines put the cap top ~16 px under the tile's top edge at every size.
AnswerType TilesSkin::answer_type_(const Model &m) const {
  const bool facts = !m.facts.empty();
  const AnswerType types[] = {
      {f_.say_xl, 46, 121, 54, 2},
      {f_.say_l, 30, 110, 37, facts ? 3 : 4},
      {f_.answer, 18, 101, 26, facts ? 5 : 6},
      // A very long reply steps down once more before anything is cut.
      {f_.m14m, 14, 98, 19, facts ? 7 : 9},
  };
  return pick_answer_type(m, types, 4, ANS_W);
}

// The answer tile hugs its text (the thinking tile's height at least), so the
// facts sit right under it and no empty frame is left under a short answer.
// From the complete answer: the tile does not grow while it is typed.
int TilesSkin::answer_bottom_(const Model &m) const {
  const AnswerType t = answer_type_(m);
  const int n = std::max(1, std::min(t.lines, (int) wrap(t.font, m.answer, ANS_W).size()));
  const int bottom = t.base + (n - 1) * t.pitch + (t.size * 22 + 50) / 100 + 12;
  // With a picture the lower half is the picture's: the tile ends above it.
  if (!m.visual.kind.empty())
    return std::min(std::max(THINK_BOTTOM, bottom), Model::Visual::TOP - 8);
  return std::max(THINK_BOTTOM, bottom);
}

// ---------------------------------------------------------------------------
void TilesSkin::answer_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  const int bottom = answer_bottom_(m);
  conv_head_(d, m, false, bottom);
  draw_answer(d, answer_type_(m), m, ANS_X, ANS_W, K, paper());

  // key facts as pills, under the tile
  const int py = bottom + 8;
  int x = 10;
  const Color pb = tone(212);
  for (size_t i = 0; i < m.facts.size() && i < 3; i++) {
    const std::string &v = m.facts[i].first, &l = m.facts[i].second;
    const std::string ll = lower(l);
    const bool ic = contains_any(ll, T.kw_rain) || contains_any(ll, T.kw_precip);
    int w = measure(f_.m13, v) + 28 + (ic ? 18 : 0);
    int wl = l.empty() ? 0 : measure(f_.m11m, l) + 6;
    bool with_label = x + w + wl <= 390;
    if (with_label)
      w += wl;
    else if (x + w > 390)
      break;
    fill_round(d, x, py, w, 30, 15, pb);
    if (ic)
      umbrella(d, x + 19, py + 13, K);
    int tx = x + 14 + (ic ? 18 : 0);
    text(d, f_.m13, tx, py + 20, K, v, Align::LEFT, pb);
    // Black: an 11 px grey label in a grey pill broke up.
    if (with_label)
      text(d, f_.m11m, tx + measure(f_.m13, v) + 6, py + 19, K, l, Align::LEFT, pb);
    x += w + 8;
  }
  text(d, f_.m11m, 14, 292, SOFT, "Home Assistant");
  const int mw = measure(f_.m12, T.more) + 34;
  fill_round(d, 390 - mw, 276, mw, 22, 11, K);
  text(d, f_.m12, 390 - mw + 12, 291, WH, T.more, Align::LEFT, K);
  sym(d, Sym::DOWN, 372, 290, 7, WH);
}

// ---------------------------------------------------------------------------
void TilesSkin::weather_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  const Color top = tone(54);
  fill_round(d, 10, 10, 380, 114, 20, top);
  // Inside the tile with a margin: at 46 the sun stood out over its top edge.
  const float s = 36, cx = 64, cy = 68;
  if (fc_has_rain(m)) {
    cloud(d, cx, cy, s, 248, 196, false);
    for (int x : {50, 61, 72, 83})
      thick_line(d, x, 90, x - 4, 101, 2.5f, WH, true);
  } else {
    sun(d, cx + 0.944f * s, cy - 0.667f * s, 0.36f * s, 252, 215, false);
    cloud(d, cx, cy, s, 248, 196, false);
  }
  std::string hi = deg(m.fc_hi);
  text(d, f_.fc_hi, 118, 84, WH, hi, Align::LEFT, top, -3);
  text(d, f_.fc_lo, 118 + measure(f_.fc_hi, hi, -3) + 6, 84, tone(185), "/ " + deg(m.fc_lo), Align::LEFT, top);
  text(d, f_.m13, 120, 108, WH, fit(f_.m13, std::string(T.tomorrow) + " · " + lower_first(m.fc_summary), 256), Align::LEFT, top);
  text(d, f_.m13, 376, 36, WH, cap_first(m.fc_day), Align::RIGHT, top);
  // White, not light grey: 11 px grey on the dark tile read as faint.
  text(d, f_.m11m, 376, 52, WH, m.fc_date, Align::RIGHT, top);

  // chart tile
  const Color ct = tone(234);
  fill_round(d, 10, 132, 380, 110, 20, ct);
  float lo, hi_v;
  fc_range(m, lo, hi_v);
  const float lo_ref = std::floor(lo) - 2, span = std::max(7.0f, hi_v - lo_ref + 1);
  const int base = 222;
  auto X = [](float h) { return 28 + (h - 6) / 18 * 344; };
  auto Y = [&](float v) { return 214 - (v - lo_ref) / span * 62; };
  std::vector<std::pair<float, float>> pts;
  for (float h = 6; h <= 24.001f; h += 0.25f)
    pts.emplace_back(X(h), Y(fc_temp_at(m, h)));
  std::vector<std::pair<float, float>> area;
  area.emplace_back(X(6), (float) base);
  area.insert(area.end(), pts.begin(), pts.end());
  area.emplace_back(X(24), (float) base);
  fill_poly(d, area, tone(186));
  const float mx = std::max(0.7f, fc_rain_max(m));
  for (int i = 0; i < 18; i++) {
    float mm = m.fc_rain[i];
    if (std::isnan(mm) || mm < 0.05f)
      continue;
    int rh = std::max(4, (int) std::lround(mm / mx * 30));
    fill_round(d, (int) std::lround(X(6.0f + i)) - 4, base - rh, 8, rh, 4, tone(80));
  }
  polyline(d, pts, 2.6f, K);
  fill_circle(d, pts.front().first, pts.front().second, 1.3f, K);
  fill_circle(d, pts.back().first, pts.back().second, 1.3f, K);
  {
    const int pk = fc_peak_index(m);
    const float v = fc_temp_at(m, 6.0f + pk);
    float px = std::min(372.0f - 17, std::max(28.0f + 17, X(6.0f + pk))), py = Y(v);
    fill_round(d, (int) std::lround(px - 17), (int) std::lround(py - 27), 34, 19, 9, K);
    text(d, f_.m11, (int) std::lround(px), (int) std::lround(py - 13), WH, deg(v), Align::CENTER, K);
  }
  // Hours and the facts' labels black: 10 px grey on the grey tiles broke up.
  for (int h = 6; h <= 24; h += 6)
    text(d, f_.m10, (int) std::lround(X(h)), 236, K, std::to_string(h) + ":00",
         h == 6 ? Align::LEFT : h == 24 ? Align::RIGHT : Align::CENTER, ct);

  // facts
  const std::pair<const char *, const std::string *> facts[3] = {
      {T.wind, &m.fc_wind}, {T.humidity, &m.fc_humidity}, {T.sunset, &m.fc_sunset}};
  const Color ft = tone(226);
  for (int i = 0; i < 3; i++) {
    const int x = 10 + i * 128;
    fill_round(d, x, 250, 124, 42, 14, ft);
    text(d, f_.m10, x + 12, 266, K, fit(f_.m10, facts[i].first, 104), Align::LEFT, ft);
    text(d, f_.m14, x + 12, 284, K, fit(f_.m14, *facts[i].second, 104), Align::LEFT, ft);
  }
}

// ---------------------------------------------------------------------------
void TilesSkin::timer_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  status_(d, m, hhmm(m.hour, m.minute));
  const float cx = 200, cy = 146, R = 98, th = 22;
  ring(d, cx, cy, R - th / 2, 2, K);
  arc(d, cx, cy, R - th / 2, th, TOP, TOP + timer_frac(m) * 2 * PI_F, K, true);
  text(d, f_.m15, 200, (int) cy - 34, K, fit(f_.m15, m.timer_name, 140), Align::CENTER);
  fixed_digits(d, f_.timer, 200, (int) cy + 16, K, m_ss(m.timer_remaining));
  text(d, f_.m12, 200, (int) cy + 40, K, subst(T.ends_at, m.timer_end), Align::CENTER);
  pill_(d, 32, 262, 104, 30, "+1 min", false, f_.m13);
  pill_(d, 148, 262, 104, 30, cap_first(T.stop), true, f_.m13);
  pill_(d, 264, 262, 104, 30, cap_first(T.pause), false, f_.m13);
}

// ---------------------------------------------------------------------------
// LISTEN: one black tile, the voice as white rounded bars, a white pill with
// the elapsed time.
void TilesSkin::listen_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  conv_status_(d, m, true);
  fill_round(d, 10, 30, 380, 196, 20, K);
  text(d, f_.card, 30, 74, WH, T.listening, Align::LEFT, K, -1);
  fill_round(d, 300, 46, 74, 30, 15, paper());
  std::string secs = mmss(m.listen_seconds);  // "0:04", not "00:04"
  if (secs.size() == 5 && secs[0] == '0')
    secs.erase(0, 1);
  text(d, f_.m15, 337, 67, K, secs, Align::CENTER);
  for (size_t i = 0; i < m.mic_history.size(); i++) {
    float l = std::min(1.0f, std::max(0.0f, m.mic_history[i]));
    int h = std::max(3, (int) std::lround(3 + l * 84));
    fill_round(d, 16 + (int) i * 4, (int) std::lround(150 - h / 2.0f), 3, h, 1, WH);
  }
  text(d, f_.m12m, 30, 212, WH, fit(f_.m12m, std::string(T.speak_naturally) + ". " + T.stop_when_quiet, 344), Align::LEFT, K);
  pill_(d, 32, 252, 104, 30, cap_first(T.finish), false, f_.m13);
  text(d, f_.m11m, 200, 271, SOFT, fit(f_.m11m, subst(T.wake_word_is, m.wake_word), 112), Align::CENTER);
  pill_(d, 264, 252, 104, 30, cap_first(T.cancel), true, f_.m13);
}

// THINK: the question bubble and the answer tile, the tile saying what is
// happening: "Thinking…" big, the step under way under it.
void TilesSkin::think_(Display &d, const Model &m) {
  const Strings &T = *m.tr;
  conv_head_(d, m, true, THINK_BOTTOM);
  text(d, f_.card, ANS_X, 111, K, T.thinking, Align::LEFT, paper(), -1);
  const int step = std::max(0, std::min(2, m.pipeline_step));
  text(d, f_.m15, ANS_X, 140, K, fit(f_.m15, std::string(T.steps[step]) + "…", ANS_W));
  text(d, f_.m11m, 16, 271, SOFT, "Assist · Home Assistant");
  pill_(d, 264, 252, 104, 30, cap_first(T.cancel), true, f_.m13);
}

}  // namespace note4_ui
}  // namespace esphome
