#include "gt4r/input/touch_switches.h"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace gt4r::input {

using gt3r::TouchConfig;
using gt3r::TouchControls;
using gt3r::TouchLayout;
using gt3r::TouchPlacement;
using Widget = TouchControls::Widget;

namespace {

constexpr std::string_view kKey = "drive.extra";
constexpr float kUnderTop = 56;  // how far under the top of the controls' area their middles are
constexpr float kScale = 0.9f;   // of the engine's extra button
constexpr float kHit = 1.2f, kGap = 10; // (the engine's: a circle takes touches out to 1.2 x its radius)

const Widget* widget(const TouchControls& c, std::string_view key) {
    for (const Widget& w : c.widgets())
        if (key == w.key) return &w;
    return nullptr;
}

// Whether a button of radius `r` at (x, y) has its touch area clear of every control shown on `c`.
bool clear_of(const TouchControls& c, float x, float y, float r) {
    const float hr = r * kHit;
    for (const Widget& w : c.widgets()) {
        if (w.hidden || w.kind == Widget::Kind::Steering) continue;
        if (w.shape == Widget::Shape::Circle) {
            if (std::hypot(w.x - x, w.y - y) < hr + w.w * kHit + kGap - 0.5f) return false;
        } else if (x + hr > w.x && x - hr < w.x + w.w && y + hr > w.y && y - hr < w.y + w.h) {
            return false;
        }
    }
    return true;
}

bool same_settings(const TouchConfig& a, const TouchConfig& b) {
    return a.mode == b.mode && a.opacity == b.opacity && a.size == b.size && a.left_handed == b.left_handed;
}

} // namespace

void TouchSwitches::place(size_t i, const TouchControls& controls) {
    TouchControls& c = layouts_[i];
    const TouchConfig& from = controls.config();
    const gt3r::TouchRect screen = controls.screen();
    c.set_screen(screen.x, screen.y, screen.x + screen.w, screen.y + screen.h);
    if (!made_[i] || !same_settings(*made_[i], from)) {
        made_[i] = from;
        TouchConfig cfg = from;
        cfg.placements.clear();
        cfg.look = false, cfg.steering = TouchConfig::Steering::Buttons; // (no steering zone, which cannot be hidden)
        TouchPlacement hidden;
        hidden.hidden = true;
        for (const Widget& w : c.widgets())
            if (kKey != w.key && *w.key) cfg.set_placement(w.key, hidden);
        TouchPlacement button;
        button.scale = kScale;
        cfg.set_placement(kKey, button);
        c.configure(cfg);
    }
    // At its edge of the area the controls keep to (the hidden ones' own places give it), else the nearest place clear of the controls.
    const gt3r::TouchRect steer = c.group_bounds("drive.steer"), gas = c.group_bounds("drive.gas"), pause = c.group_bounds("drive.pause");
    const Widget* own = widget(c, kKey);
    if (!own || steer.w <= 0 || gas.w <= 0) return;
    const float r = own->w, in = i == kLine ? 1.0f : -1.0f;
    const float x0 = i == kLine ? std::min(steer.x, gas.x) + r : std::max(steer.x + steer.w, gas.x + gas.w) - r, y0 = std::max(pause.y + kUnderTop, pause.y + r);
    const auto fits = [&](float x, float y) {
        if (x - r < screen.x || x + r > screen.x + screen.w || y - r < pause.y - 0.5f || y + r > screen.y + screen.h || !clear_of(controls, x, y, r)) return false;
        for (size_t k = i + 1; k < kCount; ++k) // (the ones placed before)
            if (!clear_of(layouts_[k], x, y, r)) return false;
        return true;
    };
    float at_x = x0, at_y = y0, nearest = 1e9f;
    for (float dx = 0; dx <= 200; dx += 8)
        for (float dy = -56; dy <= 120; dy += 8)
            if (const float d = dx * dx + dy * dy; d < nearest && fits(x0 + in * dx, y0 + dy)) at_x = x0 + in * dx, at_y = y0 + dy, nearest = d;
    if (std::fabs(own->x - at_x) < 1.5f && std::fabs(own->y - at_y) < 1.5f) return;
    TouchConfig cfg = c.config();
    cfg.set_placement(kKey, c.placement_at(kKey, at_x, at_y));
    c.configure(cfg);
}

void TouchSwitches::update(double dt, const TouchControls& controls, const Shown& shown) {
    for (TouchControls& c : layouts_)
        if (controls.layout() != TouchLayout::Driving) c.set_layout(TouchLayout::None);
    for (size_t i = kCount; i-- > 0;) { // (LINE first: GHOST keeps clear of it)
        TouchControls& c = layouts_[i];
        c.set_extra_button(0, " "); // (blank: the symbol is drawn over it)
        c.set_layout(shown[i] && controls.layout() == TouchLayout::Driving ? TouchLayout::Driving : TouchLayout::None);
        if (c.layout() != TouchLayout::None) place(i, controls);
        if (controls.visible()) c.note_touch();
        else c.note_other_input();
        c.update(dt, 0);
    }
}

bool TouchSwitches::hit(float x, float y) const {
    return std::any_of(layouts_.begin(), layouts_.end(), [&](const TouchControls& c) { return c.hit(x, y); });
}

bool TouchSwitches::finger_down(gt3r::u64 id, float x, float y, float pressure) {
    for (TouchControls& c : layouts_)
        if (c.hit(x, y)) return c.finger_down(id, x, y, pressure);
    return false;
}

void TouchSwitches::finger_up(gt3r::u64 id) {
    for (TouchControls& c : layouts_) c.finger_up(id);
}

void TouchSwitches::release_all() {
    for (TouchControls& c : layouts_) c.release_all();
}

} // namespace gt4r::input
