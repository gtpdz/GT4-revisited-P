#pragma once

// The symbols on GHOST and LINE (input/touch_switches.h), drawn over the engine's blank buttons in its touch controls' colors.

#include "gt4r/input/touch_switches.h"

namespace gt3r {
class Ui;
}

namespace gt4r {

// The symbol of `which` on its button of `c`, shifted by (dx, dy) UI units as gt3r::draw_touch_controls draws the button.
void draw_touch_symbol(gt3r::Ui& ui, const gt3r::TouchControls& c, input::TouchSwitches::Which which, float dx, float dy);

} // namespace gt4r
