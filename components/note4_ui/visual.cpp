#include "visual.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include "ui_util.h"

namespace esphome {
namespace note4_ui {

using namespace uu;

namespace {

// The answer screen is a 1-bit refresh: black, white, and ink greys that the
// driver thresholds (no tone fills, they would turn into outlines).
const Color K = ink(0);
const Color WH = ink(255);
const Color MUTED = ink(80);
const Color GRID = ink(170);

const int X0 = 16, X1 = 384;  // page margins

std::string trim(const std::string &s) {
  size_t a = 0, b = s.size();
  while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\n'))
    a++;
  while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\n'))
    b--;
  return s.substr(a, b - a);
}

// "12,5", "-3", "1 200", "−4", "21.5°C" -> the number; NAN when the text does
// not start with one. Agents write numbers every which way.
float parse_num(const std::string &s) {
  std::string t;
  for (size_t i = 0; i < s.size(); i++) {
    const unsigned char c = s[i];
    if (c == 0xE2 && i + 2 < s.size() && (unsigned char) s[i + 1] == 0x88 && (unsigned char) s[i + 2] == 0x92) {
      t += '-';  // U+2212 minus sign
      i += 2;
    } else if (c == 0xC2 && i + 1 < s.size() && (unsigned char) s[i + 1] == 0xA0) {
      i++;  // no-break space (thousands)
    } else if (c != ' ') {
      t += c == ',' ? '.' : (char) c;
    }
  }
  const char *b = t.c_str();
  char *e = nullptr;
  const float v = strtof(b, &e);
  return e == b ? NAN : v;
}

// A unit short enough to follow every value ("4°", "30%"). A longer one
// ("zł", "km/h", "kWh") is written once, beside the title.
bool unit_inline(const std::string &u) { return u == "%" || u.rfind("°", 0) == 0; }

std::string with_unit(const std::string &v, const std::string &u) {
  if (u.empty() || !unit_inline(u))
    return v;
  const char *mark = u == "%" ? "%" : "°";
  return v.find(mark) != std::string::npos ? v : v + mark;
}

bool only_chars(const std::string &s, const char *allowed) {
  if (s.empty())
    return false;
  for (char c : s)
    if (strchr(allowed, c) == nullptr)
      return false;
  return true;
}

struct Item {
  std::string label, value;
  float v;
};

// A number as the screen's language writes it: agents send "3.5", Polish
// reads "3,5". Only a dot between two digits changes, so "2.5 mm" does and
// "ok." does not.
std::string local_decimals(const std::string &s, char sep) {
  if (sep == '.')
    return s;
  std::string out = s;
  for (size_t i = 1; i + 1 < out.size(); i++)
    if (out[i] == '.' && isdigit((unsigned char) out[i - 1]) && isdigit((unsigned char) out[i + 1]))
      out[i] = sep;
  return out;
}

// The data in step, at most `cap` items. A list sent as labels only (no
// values) is read as values: those are its lines. Values of the charts and
// the number get the language's decimal separator; a list's rows are text.
std::vector<Item> items(const Model &m, size_t cap) {
  const char sep = m.visual.kind == "list" || m.tr == nullptr ? '.' : m.tr->decimal_sep;
  std::vector<std::string> labels = m.visual.labels, values = m.visual.values;
  if (values.empty())
    values.swap(labels);
  std::vector<Item> out;
  for (size_t i = 0; i < values.size() && out.size() < cap; i++) {
    const std::string v = trim(values[i]);
    const std::string l = i < labels.size() ? trim(labels[i]) : std::string();
    if (v.empty() && l.empty())
      continue;
    out.push_back({l, local_decimals(v, sep), parse_num(v)});
  }
  return out;
}

// Every how many items a label fits under its column (1 = all of them).
int label_step(Font *f, const std::vector<Item> &it, float slot) {
  int w = 0;
  for (const auto &i : it)
    w = std::max(w, measure(f, i.label));
  int step = 1;
  while (step < 4 && step < (int) it.size() && w + 6 > slot * step)
    step++;
  return step;
}

// Text centred on cx but kept inside the margins.
void text_in(Display &d, Font *f, float cx, int y, Color c, const std::string &s, Color bg = paper()) {
  const int w = measure(f, s);
  const int x = std::max(X0, std::min(X1 - w, (int) std::lround(cx - w / 2.0f)));
  text(d, f, x, y, c, s, Align::LEFT, bg);
}

// ---------------------------------------------------------------------------
// The picture's half: white over whatever the skin had there (its hints, its
// facts), a rule, and the title as a caps label with a long unit beside it.
// Returns the first row free for the picture.
int frame(Display &d, const Model &m, const PageFonts &f) {
  const int top = Model::Visual::TOP;
  fill_rect(d, 0, top - 6, W, H - top + 6, paper());
  hline(d, X0, X1, top, K, 2);
  const auto &V = m.visual;
  const std::string unit = unit_inline(V.unit) ? std::string() : trim(V.unit);
  const int unit_w = unit.empty() ? 0 : measure(f.small, unit) + 10;
  const std::string t = fit(f.label, upper(trim(V.title)), X1 - X0 - unit_w, 1.2f);
  text(d, f.label, X0, top + 17, MUTED, t, Align::LEFT, paper(), 1.2f);
  if (!unit.empty())
    text(d, f.small, X0 + measure(f.label, t, 1.2f) + (t.empty() ? 0 : 10), top + 17, MUTED, unit);
  return top + 24;
}

// ---------------------------------------------------------------------------
// BARS: one column per item from a zero line, the values over them (all when
// they fit, else the highest, the lowest and the last), the labels under.
void bars(Display &d, const Model &m, const PageFonts &f, int top, int bottom) {
  const auto it = items(m, 16);
  if (it.empty())
    return;
  float lo = 0, hi = 0;
  int imax = -1, imin = -1;
  for (size_t i = 0; i < it.size(); i++) {
    if (std::isnan(it[i].v))
      continue;
    if (imax < 0 || it[i].v > it[imax].v)
      imax = i;
    if (imin < 0 || it[i].v < it[imin].v)
      imin = i;
    lo = std::min(lo, it[i].v);
    hi = std::max(hi, it[i].v);
  }
  const bool neg = lo < 0;
  if (hi - lo < 1e-6f)
    hi = lo + 1;
  const int n = (int) it.size();
  const float slot = (X1 - X0) / (float) n;
  const int y_lo = bottom - 20 - (neg ? 16 : 0);  // the lowest bar's end
  const int y_hi = top + 18;                      // the highest bar's end; its value above
  auto ypos = [&](float v) { return (int) std::lround(y_lo - (v - lo) / (hi - lo) * (y_lo - y_hi)); };
  const int zero = ypos(0);
  const int bw = (int) std::max(4.0f, std::min(slot * 0.6f, 46.0f));
  int val_w = 0;
  for (const auto &i : it)
    val_w = std::max(val_w, measure(f.small, with_unit(i.value, m.visual.unit)));
  const bool all_vals = val_w + 4 <= slot;
  const int step = label_step(f.small, it, slot);

  for (int i = 0; i < n; i++) {
    const float cx = X0 + slot * (i + 0.5f);
    const auto &e = it[i];
    if (!std::isnan(e.v)) {
      const int y = ypos(e.v), y0 = std::min(y, zero), h = std::max(2, std::abs(y - zero));
      fill_rect(d, (int) std::lround(cx - bw / 2.0f), y0, bw, h, K);
      if (all_vals || i == imax || i == imin || i == n - 1) {
        const std::string s = with_unit(e.value, m.visual.unit);
        if (e.v >= 0)
          text_in(d, f.small, cx, y0 - 5, K, s);
        else
          text_in(d, f.small, cx, y0 + h + 14, K, s);
      }
    }
    if (i % step == 0 && !e.label.empty())
      text_in(d, f.small, cx, bottom - 3, MUTED, fit(f.small, e.label, (int) (slot * step) - 4));
  }
  hline(d, X0, X1, zero, K, 1);
}

// ---------------------------------------------------------------------------
// LINE: a trend through the points, hairlines at its top and bottom, the
// highest, the lowest and the last value written at their points.
void line(Display &d, const Model &m, const PageFonts &f, int top, int bottom) {
  const auto it = items(m, 48);
  const int n = (int) it.size();
  int imax = -1, imin = -1;
  for (int i = 0; i < n; i++) {
    if (std::isnan(it[i].v))
      continue;
    if (imax < 0 || it[i].v > it[imax].v)
      imax = i;
    if (imin < 0 || it[i].v < it[imin].v)
      imin = i;
  }
  if (imax < 0)
    return;
  float lo = it[imin].v, hi = it[imax].v;
  if (hi - lo < 1e-6f) {
    lo -= 1;
    hi += 1;
  }
  const int y_hi = top + 20, y_lo = bottom - 46;  // room for a label under the lowest point and the axis
  auto ypos = [&](float v) { return y_lo - (v - lo) / (hi - lo) * (y_lo - y_hi); };
  auto xpos = [&](int i) { return n == 1 ? 200.0f : X0 + 10 + i * (X1 - X0 - 20) / (float) (n - 1); };
  dotted_hline(d, X0, X1, (int) std::lround(ypos(it[imax].v)), GRID, 1, 3);
  dotted_hline(d, X0, X1, (int) std::lround(ypos(it[imin].v)), GRID, 1, 3);

  std::vector<std::pair<float, float>> run;
  auto flush = [&]() {
    if (run.size() >= 2)
      polyline(d, run, 3, K);
    run.clear();
  };
  for (int i = 0; i < n; i++) {
    if (std::isnan(it[i].v)) {
      flush();
      continue;
    }
    run.push_back({xpos(i), ypos(it[i].v)});
  }
  flush();
  int last = n - 1;
  while (last >= 0 && std::isnan(it[last].v))
    last--;
  for (int i = 0; i < n; i++) {
    if (std::isnan(it[i].v))
      continue;
    const bool key = i == imax || i == imin || i == last;
    if (n <= 16 || key)
      fill_circle(d, xpos(i), ypos(it[i].v), key ? 5 : 3.5f, K);
  }
  // Values on a white patch, so the line never runs through a digit.
  auto label = [&](int i, bool above) {
    const std::string s = with_unit(it[i].value, m.visual.unit);
    const int w = measure(f.body, s);
    const float cx = std::max(X0 + w / 2.0f + 2, std::min(X1 - w / 2.0f - 2, xpos(i)));
    const int y = (int) std::lround(ypos(it[i].v)) + (above ? -10 : 23);
    fill_rect(d, (int) (cx - w / 2.0f) - 3, y - 14, w + 6, 18, paper());
    text(d, f.body, (int) std::lround(cx - w / 2.0f), y, K, s);
  };
  label(imax, true);
  if (imin != imax)
    label(imin, false);
  if (last != imax && last != imin && last >= 0)
    label(last, it[last].v >= (lo + hi) / 2);

  const float slot = n > 1 ? (X1 - X0 - 20) / (float) (n - 1) : 368;
  const int step = label_step(f.small, it, slot);
  for (int i = 0; i < n; i += step)
    if (!it[i].label.empty())
      text_in(d, f.small, xpos(i), bottom - 3, MUTED, fit(f.small, it[i].label, (int) (slot * step) - 4));
}

// ---------------------------------------------------------------------------
// LIST: rows of label and text (a plan: "8:00  Maths"), or numbered steps
// when there are no labels (a recipe, a route). As many rows as fit; the last
// one says how many more there are.
void list(Display &d, const Model &m, const PageFonts &f, int top, int bottom) {
  const auto it = items(m, 12);
  const int n = (int) it.size();
  if (n == 0)
    return;
  bool numbered = true, times = true;
  for (const auto &e : it) {
    if (!e.label.empty())
      numbered = false;
    if (!only_chars(e.label, "0123456789:â"))
      times = false;
  }
  Font *lf = times ? f.time : f.body;
  int lw = 0;
  for (const auto &e : it)
    lw = std::max(lw, measure(lf, e.label));
  lw = std::min(lw, 130);
  const int vx = numbered ? X0 + 28 : X0 + lw + 14;
  const int room = X1 - vx;
  const int row_h = std::max(20, std::min(30, (bottom - top) / n));
  const int rows = std::min(n, (bottom - top) / row_h);
  const int more = n - rows;

  for (int i = 0; i < rows; i++) {
    const int y = top + i * row_h, cy = y + row_h / 2;
    if (more > 0 && i == rows - 1) {
      text(d, f.small, vx, cy + 5, MUTED, "+" + std::to_string(more + 1));
      break;
    }
    const auto &e = it[i];
    if (numbered) {
      const float r = std::min(10, row_h / 2 - 1);
      fill_circle(d, X0 + r, cy, r, K);
      text(d, f.label, (int) (X0 + r), cy + 4, WH, std::to_string(i + 1), Align::CENTER, K);
    } else {
      text(d, lf, X0, cy + (times ? 7 : 6), K, fit(lf, e.label, lw));
    }
    text(d, f.body, vx, cy + 6, K, fit(f.body, e.value, room));
    if (i + 1 < rows)
      dotted_hline(d, numbered ? vx : X0, X1, y + row_h, GRID, 1, 3);
  }
}

// ---------------------------------------------------------------------------
// NUMBER: one value, large, with its unit and what it is under it; up to
// three more figures in a column on the right ("3°C, cloudy | -7° low,
// 2 mm rain, 15 km/h wind").
void number(Display &d, const Model &m, const PageFonts &f, int top, int bottom) {
  const auto it = items(m, 4);
  if (it.empty())
    return;
  const Item &main = it[0];
  const int extras = (int) it.size() - 1;
  const int left_w = extras > 0 ? 200 : X1 - X0;
  const std::string unit = trim(m.visual.unit);
  const int unit_w = unit.empty() ? 0 : 6 + measure(f.title, unit);
  Font *bf = f.big != nullptr && only_chars(main.value, "0123456789,.-+%:") ? f.big : f.title;
  if (measure(bf, main.value) + unit_w > left_w)
    bf = f.title;
  const std::string value = fit(bf, main.value, left_w - unit_w);
  const int w = measure(bf, value) + unit_w;
  const bool caption = !main.label.empty();
  const int cap_h = bf == f.big ? 52 : 18;  // height of the digits
  const int block = cap_h + (caption ? 26 : 0);
  const int base = top + (bottom - top - block) / 2 + cap_h;
  const int x = X0 + (left_w - w) / 2;
  text(d, bf, x, base, K, value);
  if (!unit.empty())
    text(d, f.title, x + measure(bf, value) + 6, base, K, unit);
  if (caption)
    text(d, f.body, X0 + left_w / 2, base + 24, MUTED, fit(f.body, main.label, left_w), Align::CENTER);
  if (extras > 0) {
    const int x0 = X0 + left_w + 18;
    dotted_vline(d, x0 - 10, top + 4, bottom - 4, GRID, 1, 3);
    const int row_h = (bottom - top) / extras;
    for (int j = 0; j < extras; j++) {
      const auto &e = it[j + 1];
      const int yb = top + j * row_h + row_h / 2 + 8;
      // A bare number shares the main value's unit when that one is short
      // ("-7" -> "-7°"); one with its own unit ("2 mm", "15 km/h") keeps it.
      const std::string v = only_chars(e.value, "0123456789,.-+") ? with_unit(e.value, unit) : e.value;
      const std::string vs = fit(f.title, v, X1 - x0);
      text(d, f.title, x0, yb, K, vs);
      const int lx = x0 + measure(f.title, vs) + 8;
      if (lx < X1 - 20)
        text(d, f.small, lx, yb, MUTED, fit(f.small, e.label, X1 - lx));
    }
  }
}

}  // namespace

bool has_visual(const Model &m) { return !m.visual.kind.empty(); }

void visual_draw(Display &d, const Model &m, const PageFonts &f) {
  if (f.title == nullptr || f.body == nullptr || f.small == nullptr || f.label == nullptr || f.time == nullptr)
    return;
  const int top = frame(d, m, f);
  const int bottom = 296;
  const std::string &k = m.visual.kind;
  if (k == "bars")
    bars(d, m, f, top, bottom);
  else if (k == "line")
    line(d, m, f, top, bottom);
  else if (k == "number")
    number(d, m, f, top, bottom);
  else
    list(d, m, f, top, bottom);
}

}  // namespace note4_ui
}  // namespace esphome
