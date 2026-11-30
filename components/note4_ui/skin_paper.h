// Skin "paper" (style A): Literata serif like an e-book reader, Atkinson
// Hyperlegible for labels, thin rounded frames, one negative card.
#pragma once

#include "note4_ui.h"
#include "ui_util.h"

namespace esphome {
namespace note4_ui {

struct PaperFonts {
  // Literata
  Font *clock{nullptr};      // 700, clock digits
  Font *date{nullptr};       // 400 italic 17, date line
  Font *temp{nullptr};       // 600 30, temperature now
  Font *next{nullptr};       // 700 24, next event time
  Font *brief{nullptr};      // 400 italic 13, day brief sentence
  Font *card{nullptr};       // 700 28, timer card / tomorrow card numbers
  Font *title{nullptr};      // 600 16, "Now" card title, a long answer
  Font *question{nullptr};   // 400 italic 19
  Font *answer{nullptr};     // 400 22, an answer of a few sentences
  Font *say_xl{nullptr};     // 400 46, an answer of a word or two
  Font *say_l{nullptr};      // 400 32, an answer of a sentence
  Font *fc_hi{nullptr};      // 700 58
  Font *fc_lo{nullptr};      // 400 26
  Font *timer{nullptr};      // 700 48, timer digits
  Font *times{nullptr};      // 600 22, timer start / end
  Font *big{nullptr};        // 500 italic 50, the "Listening" / "Thinking…" word
  // Atkinson Hyperlegible
  Font *l9b{nullptr};    // 700 9, small caps labels
  Font *l10b{nullptr};   // 700 10, status bar, axis, footer
  Font *l11{nullptr};    // 400 11
  Font *l11i{nullptr};   // 400 italic 11
  Font *l11b{nullptr};   // 700 11, high / low numbers
  Font *l12{nullptr};    // 400 12
  Font *l12b{nullptr};   // 700 12, keycaps, chart labels
  Font *l13{nullptr};    // 400 13
  Font *l13b{nullptr};   // 700 13
  Font *l14b{nullptr};   // 700 14
};

class PaperSkin : public Skin {
 public:
  explicit PaperSkin(const PaperFonts &f) : f_(f) {}
  const char *id() const override { return "paper"; }
  void draw(Display &d, Screen s, const Model &m) override;
  std::vector<Rect> live_regions(Screen s, const Model &m) const override;

 protected:
  // steps: -1 the status icons; 0 / 1 the conversation steps in their place
  // (1 = a step is under way).
  void status_(Display &d, const Model &m, const std::string &left, bool inv, int steps = -1);
  void idle_(Display &d, const Model &m);
  void next_card_(Display &d, const Model &m, int x, int y, int w);
  void now_card_(Display &d, const Model &m, int x, int y, int w, int h);
  void conv_head_(Display &d, const Model &m, bool live);
  void think_(Display &d, const Model &m);
  void answer_(Display &d, const Model &m);
  void weather_(Display &d, const Model &m);
  void timer_(Display &d, const Model &m);
  void listen_(Display &d, const Model &m);
  uu::AnswerType answer_type_(const Model &m) const;
  PaperFonts f_;
};

}  // namespace note4_ui
}  // namespace esphome
