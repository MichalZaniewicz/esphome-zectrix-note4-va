// Announcements on paper (Screen::NOTICE): Home Assistant says something to
// the house, and the Note 4 keeps it on the screen until someone presses OK.
//
// One shared design for every skin, in four styles (NoticeStyle): a plain
// note, important (a heavy frame and a black bar), urgent (the whole screen
// in negative) and good news (confetti, centred). The icon is one of the
// Material Design Icons in notice_icons.h, named as Home Assistant names it.
//
// The screen is 1-bit: it comes up fast while the announcement is spoken, and
// its only live region, the clock in the corner, ticks as a partial refresh.
#pragma once

#include <string>
#include <vector>

#include "note4_ui.h"
#include "pages.h"

namespace esphome {
namespace note4_ui {

// "note", "important", "urgent", "joy" (and a few synonyms); NOTE for anything else.
NoticeStyle notice_style(const std::string &s);
const char *notice_style_name(NoticeStyle s);
// "mdi:washing-machine" -> "washing-machine"; an icon not compiled in -> "bullhorn".
std::string notice_icon_name(const std::string &icon);

void notice_draw(Display &d, const Model &m, const PageFonts &f);
std::vector<Rect> notice_live(const Model &m);

// Kept in RTC memory, so a notice still up when the device goes to sleep for
// the night is up again when it wakes (the e-paper shows it all night anyway).
void notice_save(const Model &m);
bool notice_restore(Model &m);

}  // namespace note4_ui
}  // namespace esphome
