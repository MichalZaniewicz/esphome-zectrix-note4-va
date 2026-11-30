// Skin "pixel": retro handheld console. Pixel fonts, double-framed windows,
// pixel icons, time bars like a health bar. Press Start 2P + VT323, 1 bpp.
#pragma once

#include "note4_ui.h"
#include "ui_util.h"

namespace esphome {
namespace note4_ui {

class PixelSkin : public Skin {
 public:
  // s: Press Start 2P 8, m: PS2P 16, say: PS2P 24, l: PS2P 32, xl: PS2P 48 (digits),
  // xxl: PS2P 56 (digits), vt: VT323 25.
  PixelSkin(Font *s, Font *m, Font *say, Font *l, Font *xl, Font *xxl, Font *vt)
      : f_s_(s), f_m_(m), f_say_(say), f_l_(l), f_xl_(xl), f_xxl_(xxl), f_vt_(vt) {}

  const char *id() const override { return "pixel"; }
  void draw(Display &d, Screen s, const Model &m) override;
  std::vector<Rect> live_regions(Screen s, const Model &m) const override;

 protected:
  void titlebar_(Display &d, const std::string &l, const std::string &r);
  void conv_bar_(Display &d, const Model &m, bool live);
  void conv_head_(Display &d, const Model &m, int wh);
  void win_(Display &d, int x, int y, int w, int h, const std::string &title);
  void button_(Display &d, int x, int cy, char key, int r, const std::string &label, int label_dx, int label_dy);
  void idle_(Display &d, const Model &m);
  void now_win_(Display &d, const Model &m);
  void listen_(Display &d, const Model &m);
  void think_(Display &d, const Model &m);
  void answer_(Display &d, const Model &m);
  void weather_(Display &d, const Model &m);
  void timer_(Display &d, const Model &m);
  uu::AnswerType answer_type_(const Model &m) const;

  Font *f_s_, *f_m_, *f_say_, *f_l_, *f_xl_, *f_xxl_, *f_vt_;
};

}  // namespace note4_ui
}  // namespace esphome
