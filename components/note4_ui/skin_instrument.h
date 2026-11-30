// Skin "instrument" (style C): a measuring device. Monospaced type, numbered
// fields, scales, a dot grid behind everything, a label for every number.
#pragma once

#include "note4_ui.h"
#include "ui_util.h"

namespace esphome {
namespace note4_ui {

struct InstrumentFonts {
  // IBM Plex Mono
  Font *clock{nullptr};  // 600 78
  Font *next{nullptr};   // 600 26, next event time
  Font *card{nullptr};   // 600 28, timer module / tomorrow
  Font *fc_hi{nullptr};  // 600 54
  Font *timer{nullptr};  // 600 42
  Font *m20s{nullptr};   // 600 20, timer side values, elapsed time
  Font *m13s{nullptr};   // 600 13, also the answer's last size (a very long reply)
  Font *m12s{nullptr};   // 600 12
  Font *m10s{nullptr};   // 600 10, values, status bar, tags, keycaps
  Font *m10{nullptr};    // 400 10, labels
  Font *m9s{nullptr};    // 600 9, small labels
  Font *m9{nullptr};     // 500 9
  Font *m8s{nullptr};    // 600 8, timeline names
  // IBM Plex Sans
  Font *answer{nullptr};  // 400 19
  Font *say_xl{nullptr};  // 400 46, a one- or two-word answer, "Thinking…"
  Font *say_l{nullptr};   // 400 30, a sentence
};

class InstrumentSkin : public Skin {
 public:
  explicit InstrumentSkin(const InstrumentFonts &f) : f_(f) {}
  const char *id() const override { return "instrument"; }
  void draw(Display &d, Screen s, const Model &m) override;
  std::vector<Rect> live_regions(Screen s, const Model &m) const override;

 protected:
  uu::AnswerType answer_type_(const Model &m) const;
  std::string fit_(Font *f, const std::string &s, int max_w) const;
  void frame_(Display &d, const Model &m, const std::string &left);
  void status_(Display &d, const Model &m, const std::string &left);
  void conv_frame_(Display &d, const Model &m, bool live);
  void in_out_(Display &d, const Model &m);
  int tag_(Display &d, const std::string &txt, int x, int y, bool inv = true, bool on_black = false);
  void module_(Display &d, int x, int w, const std::string &title);
  void idle_(Display &d, const Model &m);
  void now_module_(Display &d, const Model &m);
  void answer_(Display &d, const Model &m);
  void weather_(Display &d, const Model &m);
  void timer_(Display &d, const Model &m);
  void listen_(Display &d, const Model &m);
  void think_(Display &d, const Model &m);
  InstrumentFonts f_;
};

}  // namespace note4_ui
}  // namespace esphome
