// GHOST and LINE on the on-screen driving controls (input/touch_switches.h).

#include "test_framework.h"

#include "gt4r/input/touch_switches.h"

#include <cmath>
#include <cstdio>
#include <string_view>

using namespace gt4r;
using gt3r::TouchConfig;
using gt3r::TouchControls;
using gt4r::input::TouchSwitches;

namespace {

const TouchControls::Widget* button(const TouchControls& c) {
    const TouchControls::Widget* out = nullptr;
    for (const auto& w : c.widgets())
        if (!w.hidden) {
            CHECK(std::string_view(w.key) == "drive.extra" && !out); // (that button alone)
            out = &w;
        }
    return out;
}

struct Phone {
    TouchControls touch;
    TouchSwitches switches;
    explicit Phone(const TouchConfig& cfg = {}, float side = 0) {
        touch.configure(cfg);
        touch.set_screen(-side, 0, 640 + side, 360);
        touch.set_layout(gt3r::TouchLayout::Driving);
        touch.note_touch();
    }
    void frame(TouchSwitches::Shown shown) { touch.update(1.0 / 60, 0), switches.update(1.0 / 60, touch, shown); }
};

} // namespace

// Each is there only when asked for, and a tap within a frame is one frame held.
TEST(touch_switches_shown_and_tapped) {
    Phone p;
    p.frame({false, false});
    for (const TouchControls& c : p.switches.layouts()) CHECK(!c.visible());
    for (size_t i = 0; i < TouchSwitches::kCount; ++i) {
        TouchSwitches::Shown shown{};
        shown[i] = true;
        p.frame(shown), p.frame(shown);
        CHECK(p.switches.layouts()[i].visible() && !p.switches.layouts()[1 - i].visible());
        const TouchControls::Widget* w = button(p.switches.layouts()[i]);
        CHECK(w != nullptr);
        if (!w) continue;
        CHECK(p.switches.finger_down(1, w->x, w->y, 1.0f));
        p.switches.finger_up(1);
        p.frame(shown);
        CHECK(p.switches.held(TouchSwitches::Which(i)) && !p.switches.held(TouchSwitches::Which(1 - i)));
        p.frame(shown);
        CHECK(!p.switches.held(TouchSwitches::Which(i)));
    }
    // With the controls hidden (a pad used) they are too.
    p.touch.note_other_input();
    p.frame({true, true});
    CHECK(!p.switches.layouts()[0].visible() && !p.switches.layouts()[1].visible() && !p.switches.hit(320, 20));
}

// On the screen, LINE in its left half, GHOST in its right, apart from every control: each size, hand, screen and way to steer.
TEST(touch_switches_clear_of_the_controls) {
    for (const float size : {0.6f, 1.0f, 1.3f})
        for (const bool left : {false, true})
            for (const bool drag : {false, true})
                for (const float side : {0.0f, 70.0f}) {
                    TouchConfig cfg;
                    cfg.size = size, cfg.left_handed = left;
                    if (drag) cfg.steering = TouchConfig::Steering::Drag;
                    Phone p(cfg, side);
                    p.touch.set_extra_button(0, "NOS");
                    for (int k = 0; k < 4; ++k) p.frame({true, true});
                    const TouchControls::Widget *g = button(p.switches.layouts()[TouchSwitches::kGhost]), *l = button(p.switches.layouts()[TouchSwitches::kLine]);
                    CHECK(g && l);
                    if (!g || !l) continue;
                    CHECK(std::hypot(g->x - l->x, g->y - l->y) > 1.2f * (g->w + l->w) && l->x < 320 && g->x > 320);
                    for (const TouchControls::Widget* b : {g, l}) {
                        CHECK(b->x - b->w >= -side && b->x + b->w <= 640 + side && b->y - b->w >= 0 && b->y < 200);
                        for (const auto& w : p.touch.widgets())
                            if (!w.hidden && w.shape == TouchControls::Widget::Shape::Circle) CHECK(std::hypot(w.x - b->x, w.y - b->y) > 1.2f * (w.w + b->w));
                    }
                    if (size == 1.0f) std::printf("  left %d drag %d side %.0f: GHOST %.0f,%.0f LINE %.0f,%.0f\n", left, drag, side, g->x, g->y, l->x, l->y);
                }
}
