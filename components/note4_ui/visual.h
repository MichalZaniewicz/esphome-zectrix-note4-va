// A picture for the spoken answer: a few bars, a line, a list or one big
// number. The conversation agent picks the kind and sends the data (core.yaml
// show_visual, blueprints/script/note4_visual.yaml); everything about the
// layout - scales, labels that fit, what to leave out - is decided here, so an
// agent never has to count pixels.
//
// One design for every skin, in the shared pages' fonts (pages.h). Drawn on
// the ANSWER screen while Model::visual is set, over the lower half
// (Model::Visual::TOP down) after the skin has drawn its answer screen; the
// skin keeps the answer, typed as always, in the upper half.
#pragma once

#include <vector>

#include "note4_ui.h"
#include "pages.h"

namespace esphome {
namespace note4_ui {

bool has_visual(const Model &m);
void visual_draw(Display &d, const Model &m, const PageFonts &f);

}  // namespace note4_ui
}  // namespace esphome
