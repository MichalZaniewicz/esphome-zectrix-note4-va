// Skin "atlas": the flagship, designed on the panel itself rather than ported
// from a mockup. Built on what was measured (2026-11-29/30):
//   - the page of the day and the forecast are 16-grey pages; only the clock
//     (and a running timer) tick as partial refreshes, on white;
//   - greys carry hierarchy (bands, the day track, chart areas), never sit
//     under live content;
//   - text of 16 px and less is hinted 1-bit, larger text anti-aliases;
//   - conversation and timer screens are pure black and white for speed.
// Today's plan, the house and the night clock use the shared pages, which are
// drawn in the same type family.
#pragma once

#include "note4_ui.h"

namespace esphome {
namespace note4_ui {

struct AtlasFonts {
  // Inter Tight
  Font *clock{nullptr};  // 500 96, page-of-the-day clock digits
  Font *hero{nullptr};   // 600 72, tomorrow's high
  Font *timer{nullptr};  // 600 84, timer digits
  Font *temp{nullptr};   // 600 44, temperature now, tomorrow's low
  Font *big{nullptr};    // 700 34, "Listening" / "One moment…"
  Font *num{nullptr};    // 700 26, times and key facts
  Font *title{nullptr};  // 700 21, sentences that matter (now card, summary, question)
  Font *say_xl{nullptr};  // 600 46, a short answer
  Font *say_l{nullptr};   // 600 32, an answer of a sentence or two
  // Inter
  Font *say_m{nullptr};   // 500 24, a medium answer
  Font *text{nullptr};   // 500 19, a long answer
  Font *body{nullptr};   // 600 15, hinted
  Font *small{nullptr};  // 500 13, hinted
  Font *label{nullptr};  // 700 10, caps labels, hinted
};

class AtlasSkin : public Skin {
 public:
  explicit AtlasSkin(const AtlasFonts &f) : f_(f) {}
  const char *id() const override { return "atlas"; }
  void draw(Display &d, Screen s, const Model &m) override;
  std::vector<Rect> live_regions(Screen s, const Model &m) const override;

 protected:
  void top_(Display &d, const Model &m, const std::string &left);
  void idle_(Display &d, const Model &m);
  void now_band_(Display &d, const Model &m, int y);
  void day_track_(Display &d, const Model &m, int y);
  void weather_(Display &d, const Model &m);
  void listen_(Display &d, const Model &m);
  void steps_strip_(Display &d, const Model &m, bool live);
  void conv_head_(Display &d, const Model &m, bool live);
  void think_(Display &d, const Model &m);
  void answer_(Display &d, const Model &m);
  void timer_(Display &d, const Model &m);
  int answer_lines_(const Model &m) const { return m.facts.empty() ? 8 : 6; }
  struct AnswerType {
    Font *font;
    int size, base, pitch, lines;  // px size, first baseline, line pitch, max lines
  };
  AnswerType answer_type_(const Model &m) const;
  AtlasFonts f_;
};

}  // namespace note4_ui
}  // namespace esphome
