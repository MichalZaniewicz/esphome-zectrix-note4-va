// Shared helpers for the paper, swiss, instrument and tiles skins:
// text utilities (case mapping, language-aware date bits), forecast maths, answer typing layout and a few
// pictograms that several mockups share (cloud, sun, keycap).
#pragma once

#include <string>
#include <vector>

#include "note4_ui.h"

namespace esphome {
namespace note4_ui {
namespace uu {

// Grey text on white (the mockups' ttext()). On a 1-bit refresh ink is
// thresholded (zectrix_epd INK_WHITE_MIN), so the lighter the grey, the more
// of each anti-aliased stroke falls on the white side: at 120 small text broke
// into fragments on the panel. Capped at 96, which keeps small strokes whole
// on 1-bit and still reads as a dark grey on a 16-grey refresh.
inline Color grey(uint8_t g) { return ink(g < 96 ? g : 96); }

// ---- text ----
// Case mapping covers ASCII, Latin-1 and Latin Extended-A (strings.h).
std::string upper(const std::string &s);
std::string lower(const std::string &s);
std::string cap_first(const std::string &s);    // "wednesday" -> "Wednesday"
std::string lower_first(const std::string &s);  // "Rain from 15:00" -> "rain from 15:00"
// A weekday name in any language -> T's short form ("Tuesday" -> "tue").
std::string weekday_short(const Strings &T, const std::string &weekday);
std::string ddmm(const std::string &date);               // "17 November" -> "17.11"
std::string first_clause(const std::string &s);          // "Fog, then sun" -> "Fog"
// Cut `s` with a trailing ellipsis so it fits in max_w.
std::string fit(Font *f, const std::string &s, int max_w, float ls = 0);
// For sentences: whole if it fits, else its first clause ("Cloudy, rain later"
// -> "Cloudy") if that fits, else fit(). Reads better than a word cut in half.
std::string fit_phrase(Font *f, const std::string &s, int max_w);
// wrap() into at most max_lines; when the sentence needs more, the first clause.
std::vector<std::string> wrap_phrase(Font *f, const std::string &s, int max_w, int max_lines);
// wrap() limited to max_lines; the last kept line gets an ellipsis if text was cut.
std::vector<std::string> wrap_lines(Font *f, const std::string &s, int max_w, int max_lines);
std::vector<std::string> split_words(const std::string &s);

// ---- numbers ----
std::string deg(float v);          // "4°", "-3°", "–" when NAN
std::string signed_deg(float v);   // "+4°", "-3°"
std::string signed_int(int v);     // "+4", "-3", "0" -> "+0"
std::string fmt1(float v);         // "4.0"
std::string dur_label(int s);      // 300 -> "5 min", 90 -> "1:30"
bool parse_hhmm(const std::string &s, int &h, int &m);

// ---- model ----
float now_hours(const Model &m);              // clamped to the 6..22 day axis
float timer_frac(const Model &m);             // remaining / total, 0..1
// A running timer on the page of the day: whole minutes left, rounded up, and
// "8 min". The page refreshes once a minute for it (core.yaml ui_timer_sync);
// the seconds belong to the timer screen.
int timer_minutes_left(const Model &m);
std::string timer_minutes(const Model &m);
float fc_temp_at(const Model &m, float h);    // smooth (cosine) between hourly values, h in 6..24
void fc_range(const Model &m, float &lo, float &hi);  // min/max of the hourly temperatures
int fc_peak_index(const Model &m);           // index (hour - 6) of the warmest hour
float fc_rain_max(const Model &m);
float fc_rain_sum(const Model &m);
bool fc_has_rain(const Model &m);
std::string brief_text(const Model &m);       // NowLevel::BRIEF sentence: now_body, else now_title
// The evening brief is about tomorrow: Home Assistant starts it with the word
// for tomorrow. Its label then says "Tomorrow", the morning's "Today".
bool brief_about_tomorrow(const Model &m);
std::string brief_label(const Model &m);
std::string now_kind(const Strings &T, const std::string &icon);  // "window" -> "Window", "wind" -> "Warning", ...
// "T-02:18" style countdown to next_time, or "" when it cannot be computed.
std::string countdown(const Model &m);

// ---- answer typing ----
struct AnswerLayout {
  std::vector<std::string> lines;  // displayed lines (only the words shown so far)
  int cursor_line = 0;             // index into `lines` of the line being typed
  int cursor_w = 0;                // width of that line's text
  bool typing = false;             // answer_words_shown hides some words
  bool scrolled = false;           // more lines than fit; window follows the cursor
  int max_lines = 0;
};
// Lays out the whole answer first (lines never reflow while typing), then
// keeps the shown words. A complete answer that does not fit ends with "…".
AnswerLayout layout_answer(Font *f, const Model &m, int max_w, int max_lines);
// Live rects while typing: the current line plus the one above (the cursor
// block leaves it when a line wraps). Line i occupies
// [y0 + i*pitch - up, y0 + i*pitch - up + h). Whole block when scrolled.
std::vector<Rect> typing_rects(const AnswerLayout &L, int x, int w, int y0, int pitch, int up, int h);

// ---- conversation ----
// The three steps of a conversation (speech, Home Assistant, answer) as one
// line, right-aligned at x on baseline y, for the top bar of the listening,
// thinking and answer screens: a tick for a step done, a dot for the one under
// way, a ring for one to come. `live` false (an answer) has no step under way,
// so an error answer keeps rings where it stopped. Marks are centred on cy.
// Shape tells the states apart, not grey: conversation screens are 1-bit.
// Returns the strip's left edge.
int steps_strip(Display &d, Font *f, const Model &m, int x, int y, int cy, bool live, Color c, Color bg,
                float ls = 0, bool caps = true);
// The strip's width (text, marks and gaps): its left edge, for live rects.
int steps_strip_width(Font *f, const Model &m, float ls = 0, bool caps = true);

// The answer's type, sized to its length: a skin lists sizes largest first
// and the answer takes the first one it fits whole (wrap() lines <= `lines`,
// no line wider than `w`); the last entry is the fallback. Chosen from the
// complete answer, so the size never changes while it is being typed.
struct AnswerType {
  Font *font;
  int size;   // nominal px (cursor and live rects scale with it)
  int base;   // first baseline
  int pitch;  // line pitch
  int lines;  // most lines at this size
};
AnswerType pick_answer_type(const Model &m, const AnswerType *types, int n, int w);
// The answer at type t: its lines from x, and the typing cursor block.
void draw_answer(Display &d, const AnswerType &t, const Model &m, int x, int w, Color c, Color bg);
// Live rects while it is being typed (empty when complete).
std::vector<Rect> answer_rects(const AnswerType &t, const Model &m, int x, int w);

// ---- pictograms ----
// Mockup cloud: three circles and a base, vertical tone gradient top->bottom,
// optional 2 px ink outline.
void cloud(Display &d, float cx, float cy, float s, uint8_t top, uint8_t bottom, bool outline,
           Color outline_c = ink(0));
// Radial-gradient sun disc (tone), optionally with eight ink rays and an ink rim.
void sun(Display &d, float cx, float cy, float r, uint8_t inner, uint8_t outer, bool rays, Color line_c = ink(0));
// Moon crescent (tone fill + optional ink rim).
void moon(Display &d, float cx, float cy, float r, uint8_t g, bool rim);
// Bolt for thunderstorms.
void bolt(Display &d, float x, float y, float s, Color c);
// Keycap: rounded 16 px square with a ▲ ▼ ● symbol and a label (mockup keycap()).
void keycap(Display &d, Font *f, Sym s, const std::string &label, int x, int y, Align a, Color c = ink(0),
            Color bg = paper());
// Hint: bare symbol (size 8) and label (mockup hint()).
void hint(Display &d, Font *f, Sym s, const std::string &label, int x, int y, Align a, Color c = ink(0),
          Color bg = paper());
// HA weather condition pictogram built from cloud/sun/moon. (cx, cy, s) are
// the cloud's centre and scale, as in the mockups' cloud(cx, cy, s).
struct IconStyle {
  bool outline = true;          // 2 px ink rim around the cloud
  uint8_t cloud_top = 252, cloud_bottom = 176;
  uint8_t sun_inner = 245, sun_outer = 150;
  bool sun_rays = true;         // rays + rim (paper); false = soft disc (tiles)
  Color line = ink(0);          // rain strokes, snow dots, wind lines
  float line_w = 2.0f;
  bool round = false;           // round caps on rain strokes
};
void weather_icon(Display &d, const std::string &cond, float cx, float cy, float s, const IconStyle &st);
// Check mark stroke.
void check(Display &d, float x, float y, float s, float w, Color c);

}  // namespace uu
}  // namespace note4_ui
}  // namespace esphome
