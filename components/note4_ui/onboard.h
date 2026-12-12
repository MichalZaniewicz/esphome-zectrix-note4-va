// First-run setup on the device's own screen (Screen::SETUP).
//
// After a fresh install from the web page the device asks four questions with
// its buttons, UP / DOWN to choose and OK to confirm: the screen language, the
// room, whether to listen for the wake word on battery, and the look (the real
// page of the day in each skin). Then it says hello and how Home Assistant
// finds it. Note4UI::onboard_* runs the steps; this file draws them.
//
// Every screen is 1-bit, so moving the highlight is a partial refresh (no
// flash); a new question is a full black-and-white one.
#pragma once

#include <string>
#include <vector>

#include "note4_ui.h"

namespace esphome {
namespace note4_ui {

struct PageFonts;

// The screen languages in the order they are offered (strings_for codes).
extern const char *const ONBOARD_LANGS[6];

// LANGUAGE, ROOM, LISTEN and DONE (LOOK is the skin's own page, Note4UI::draw).
void onboard_draw(Display &d, const Model &m, const PageFonts &f);
// The bar over the skin's page on the LOOK step: "▲ ▼ atlas 1/9 · OK keep".
void onboard_look_bar(Display &d, const Model &m, const PageFonts &f, const std::string &skin, int n, int total);
// A model for the LOOK preview: the device's own, with sample weather and a
// sample day where Home Assistant has sent nothing yet, so a fresh device does
// not judge a skin by its empty page.
Model onboard_preview_model(const Model &m);

}  // namespace note4_ui
}  // namespace esphome
