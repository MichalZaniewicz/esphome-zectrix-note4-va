// The pages every skin gets: today's plan (AGENDA), the house (HOME) and the
// night clock (NIGHT). A neutral design with its own fonts (core.yaml, page_*),
// drawn unless the active skin draws the page itself (Skin::own_page).
//
// Designed for the measured panel: AGENDA and HOME are static and use the 16
// greys; NIGHT is a grey page whose clock ticks as a partial refresh, so the
// clock sits on white.
#pragma once

#include <vector>

#include "note4_ui.h"

namespace esphome {
namespace note4_ui {

struct PageFonts {
  Font *clock{nullptr};  // night clock digits
  Font *title{nullptr};  // page titles, home values
  Font *time{nullptr};   // agenda times
  Font *body{nullptr};   // agenda titles, chips (hinted, 1-bit)
  Font *small{nullptr};  // secondary text (hinted, 1-bit)
  Font *label{nullptr};  // caps labels (hinted, 1-bit)
  Font *value{nullptr};  // house values: digits only, larger than title
  Font *big{nullptr};    // a visual answer's one number (visual.cpp)
  // An announcement's headline (notice.cpp): 40, 34 and 28 px; below that, title.
  Font *notice_xl{nullptr};
  Font *notice_l{nullptr};
  Font *notice_m{nullptr};
};

bool page_screen(Screen s);  // AGENDA, HOME, NIGHT
void pages_draw(Display &d, Screen s, const Model &m, const PageFonts &f);
std::vector<Rect> pages_live(Screen s, const Model &m);

}  // namespace note4_ui
}  // namespace esphome
