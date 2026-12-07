#pragma once

// Ours: GHOST and LINE on the on-screen driving controls: the best lap's ghost and a test's driving line shown or hidden, each there
// only while the run has one (Screen::touch_switches). The engine's driving layout has room for one button of an app's own
// (set_extra_button: NOS), so each of these is a layout of its own with that button alone. They sit where a
// pad has L1 and R1: LINE at the screen's left edge, GHOST at its right, under the race display's corners (the place and lap, the
// lap times), clear of every control shown (ones the player moved too). Their symbols: app/touch_symbols.h.

#include "input/touch_controls.h"

#include <array>
#include <optional>

namespace gt4r::input {

class TouchSwitches {
public:
    enum Which : size_t { kGhost, kLine, kCount };
    using Shown = std::array<bool, kCount>;

    // A frame: the buttons shown, placed by `controls` (the on-screen controls, updated) and as visible as they are.
    void update(double dt, const gt3r::TouchControls& controls, const Shown& shown);
    // Held by a finger in the last update (a tap within a frame too).
    bool held(Which w) const { return layouts_[w].pad().extra != 0; }
    // Whether (x, y), UI units, is on one of them; a finger there is theirs, not the controls'.
    bool hit(float x, float y) const;
    bool finger_down(gt3r::u64 id, float x, float y, float pressure);
    void finger_up(gt3r::u64 id);
    void release_all();
    std::array<gt3r::TouchControls, kCount>& layouts() { return layouts_; }
    const std::array<gt3r::TouchControls, kCount>& layouts() const { return layouts_; }

private:
    void place(size_t i, const gt3r::TouchControls& controls);
    std::array<gt3r::TouchControls, kCount> layouts_;
    std::array<std::optional<gt3r::TouchConfig>, kCount> made_; // the controls' settings each was made with
};

} // namespace gt4r::input
