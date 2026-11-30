// Skin "poster": poster geometry. A big black circle with the clock, quarter
// circles as background, black bars. Archivo Black + Archivo.
#pragma once

#include "note4_ui.h"
#include "ui_util.h"

namespace esphome {
namespace note4_ui {

class PosterSkin : public Skin {
 public:
  // clock: Archivo Black 56 (digits), huge: 118 (digits), timer: 44 (digits),
  // num: 30 (digits), head: Archivo Black 22, val: Archivo Black 14,
  // body: Archivo 19, bold: Archivo 700 13, small: Archivo 600 12, label: Archivo 700 10,
  // say_xl: Archivo Black 44, say_l: Archivo Black 30 (the answer, sized to its length).
  PosterSkin(Font *clock, Font *huge, Font *timer, Font *num, Font *head, Font *val, Font *body, Font *bold,
             Font *small, Font *label, Font *say_xl, Font *say_l)
      : f_clock_(clock),
        f_huge_(huge),
        f_timer_(timer),
        f_num_(num),
        f_head_(head),
        f_val_(val),
        f_body_(body),
        f_bold_(bold),
        f_small_(small),
        f_label_(label),
        f_say_xl_(say_xl),
        f_say_l_(say_l) {}

  const char *id() const override { return "poster"; }
  void draw(Display &d, Screen s, const Model &m) override;
  std::vector<Rect> live_regions(Screen s, const Model &m) const override;

 protected:
  void idle_(Display &d, const Model &m);
  void now_card_(Display &d, const Model &m);
  void listen_(Display &d, const Model &m);
  void think_(Display &d, const Model &m);
  void answer_(Display &d, const Model &m);
  void weather_(Display &d, const Model &m);
  void timer_(Display &d, const Model &m);
  void steps_(Display &d, const Model &m, bool live);
  std::vector<std::string> question_lines_(const Model &m) const;
  int head_dy_(const Model &m) const;
  void conv_head_(Display &d, const Model &m, bool live);
  Font *thinking_font_(const Model &m) const;
  uu::AnswerType answer_type_(const Model &m) const;

  Font *f_clock_, *f_huge_, *f_timer_, *f_num_, *f_head_, *f_val_, *f_body_, *f_bold_, *f_small_, *f_label_;
  Font *f_say_xl_, *f_say_l_;
};

}  // namespace note4_ui
}  // namespace esphome
